#include "services.h"
#include "../json/host.h"
#include "zx/runtime.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * Data from an app's earlier version, to carry over once: reads a text file
 * below that version's own data folder ($XDG_DATA_HOME/FOLDER, otherwise
 * ~/.local/share/FOLDER). Folder and path are checked: plain names only,
 * no absolute paths and no "." or ".." parts.
 */

enum { TEXT_LIMIT = 16 * 1024 * 1024 };

static ZxValue field(ZxRuntime *runtime, ZxValue value, const char *name) {
  return value.type == ZX_OBJECT ? zx_get(runtime, value, zx_utf8(runtime, name))
                                 : zx_void();
}

static int ascii(ZxValue value, char *out, size_t size) {
  if (value.type != ZX_STRING || value.heap->length == 0 ||
      value.heap->length >= size) {
    return 0;
  }
  for (size_t i = 0; i < value.heap->length; i++) {
    unsigned code = value.heap->text[i];
    if (code < 32 || code >= 127 || code == '\\') {
      return 0;
    }
    out[i] = (char)code;
  }
  out[value.heap->length] = 0;
  return 1;
}

/* A relative path of plain parts. */
static int safe(const char *path) {
  if (path[0] == '/') {
    return 0;
  }
  const char *part = path;
  for (;;) {
    const char *end = strchr(part, '/');
    size_t length = end ? (size_t)(end - part) : strlen(part);
    if (length == 0 || (length == 1 && part[0] == '.') ||
        (length == 2 && part[0] == '.' && part[1] == '.')) {
      return 0;
    }
    if (!end) {
      return 1;
    }
    part = end + 1;
  }
}

static int open_file(const char *base, const char *folder, char *path) {
  int directory = open(base, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
  const int directory_flags = O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC;
  const char *part = folder;
  while (directory >= 0) {
    int next = openat(directory, part, directory_flags);
    close(directory);
    if (next < 0) {
      return -1;
    }
    char *separator = strchr(path, '/');
    if (!separator) {
      int file = openat(next, path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
      close(next);
      return file;
    }
    *separator = 0;
    directory = next;
    part = path;
    path = separator + 1;
  }
  return -1;
}

/* Replies are raw JSON data. A value with no RFC 8259 form is a defect in
 * this provider: fail with its name instead of dropping it. */
static ZxValue migrate_wire(ZxRuntime *r, ZxValue data) {
  ZiranJsonHostResult written = ziran_json_host_write(r, data);
  if (written.error) {
    zx_error("migrate JSON data: %s", written.error);
  }
  return written.value;
}

static ZxValue call(ZxRuntime *runtime, void *state, ZxValue input) {
  (void)state;
  ZxValue request = ziran_json_host_read(runtime, input).value;
  char folder[128], path[1024], default_base[4096];
  const char *base = getenv("XDG_DATA_HOME");
  if (!ascii(field(runtime, request, "folder"), folder, sizeof folder) ||
      !ascii(field(runtime, request, "path"), path, sizeof path) ||
      strchr(folder, '/') || !safe(folder) || !safe(path)) {
    return zx_utf8(runtime, "{\"error\":\"request\"}");
  }
  if (!base || !*base) {
    const char *home = getenv("HOME");
    if (!home || !*home ||
        snprintf(default_base, sizeof default_base, "%s/.local/share", home) >=
            (int)sizeof default_base) {
      return zx_utf8(runtime, "{\"error\":\"home\"}");
    }
    base = default_base;
  }
  int descriptor = open_file(base, folder, path);
  struct stat file_status;
  if (descriptor < 0) {
    return zx_utf8(runtime, "{\"missing\":true}");
  }
  if (fstat(descriptor, &file_status) || !S_ISREG(file_status.st_mode) ||
      file_status.st_size < 0 || file_status.st_size > TEXT_LIMIT) {
    close(descriptor);
    return zx_utf8(runtime, "{\"error\":\"file\"}");
  }
  FILE *file = fdopen(descriptor, "rb");
  if (!file) {
    close(descriptor);
    return zx_utf8(runtime, "{\"missing\":true}");
  }
  size_t size = (size_t)file_status.st_size;
  char *text = malloc(size + 1);
  size_t length = text ? fread(text, 1, size + 1, file) : 0;
  int failed = ferror(file);
  fclose(file);
  if (!text || failed || length != size) {
    free(text);
    return zx_utf8(runtime, "{\"error\":\"read\"}");
  }
  /* Latin-1 files keep one character per byte. */
  ZxValue value;
  if (zx_truth(field(runtime, request, "latin1"))) {
    uint16_t *wide = malloc((length + 1) * sizeof *wide);
    if (!wide) {
      free(text);
      return zx_utf8(runtime, "{\"error\":\"memory\"}");
    }
    for (size_t i = 0; i < length; i++) {
      wide[i] = (unsigned char)text[i];
    }
    value = zx_string(runtime, wide, length);
    free(wide);
  } else {
    value = zx_utf8_bytes(runtime, text, length);
  }
  free(text);
  ZxRoots roots = {runtime->roots, &value, 1};
  runtime->roots = &roots;
  ZxValue key = zx_utf8(runtime, "text");
  ZxValue result = migrate_wire(runtime, zx_object(runtime, &key, &value, 1));
  runtime->roots = roots.parent;
  return result;
}

void zx_migrate_prepare(ZxRuntime *runtime, void *platform) {
  (void)platform;
  zx_register_service(runtime, "migrate", call, NULL, NULL);
}
