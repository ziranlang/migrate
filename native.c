#include "services.h"
#include "zx/json.h"
#include "zx/runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static ZxValue call(ZxRuntime *runtime, void *state, ZxValue input) {
  (void)state;
  ZxValue request = field(runtime, zx_json_parse(runtime, input, 1), "value");
  char folder[128], path[1024], full[4096];
  const char *base = getenv("XDG_DATA_HOME"), *home = getenv("HOME");
  if (!ascii(field(runtime, request, "folder"), folder, sizeof folder) ||
      !ascii(field(runtime, request, "path"), path, sizeof path) ||
      strchr(folder, '/') || !safe(folder) || !safe(path)) {
    return zx_utf8(runtime, "{\"error\":\"request\"}");
  }
  if (base && *base) {
    snprintf(full, sizeof full, "%s/%s/%s", base, folder, path);
  } else if (home && *home) {
    snprintf(full, sizeof full, "%s/.local/share/%s/%s", home, folder, path);
  } else {
    return zx_utf8(runtime, "{\"error\":\"home\"}");
  }
  FILE *file = fopen(full, "rb");
  if (!file) {
    return zx_utf8(runtime, "{\"missing\":true}");
  }
  char *text = malloc(TEXT_LIMIT + 1);
  size_t length = text ? fread(text, 1, TEXT_LIMIT + 1, file) : 0;
  fclose(file);
  if (!text || length > TEXT_LIMIT) {
    free(text);
    return zx_utf8(runtime, "{\"error\":\"size\"}");
  }
  text[length] = 0;
  /* Latin-1 files keep one character per byte. */
  if (zx_truth(field(runtime, request, "latin1"))) {
    char *wide = malloc(length * 2 + 1);
    size_t at = 0;
    for (size_t i = 0; wide && i < length; i++) {
      unsigned char byte = (unsigned char)text[i];
      if (byte < 128) {
        wide[at++] = (char)byte;
      } else {
        wide[at++] = (char)(0xc0 | byte >> 6);
        wide[at++] = (char)(0x80 | (byte & 63));
      }
    }
    free(text);
    if (!wide) {
      return zx_utf8(runtime, "{\"error\":\"memory\"}");
    }
    wide[at] = 0;
    text = wide;
  }
  ZxValue keys[] = {zx_utf8(runtime, "text")};
  ZxValue values[] = {zx_utf8(runtime, text)};
  free(text);
  return zx_json_stringify(runtime, zx_object(runtime, keys, values, 1));
}

void zx_migrate_prepare(ZxRuntime *runtime, void *platform) {
  (void)platform;
  zx_register_service(runtime, "migrate", call, NULL, NULL);
}
