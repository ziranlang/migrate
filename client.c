#include "zx/json.h"

static ZxValue read_earlier(ZxRuntime *r, ZxValue self, const ZxValue *args,
                            size_t count) {
  (void)self;
  if (count != 4) {
    return zx_void();
  }
  ZxValue keys[] = {zx_utf8(r, "op"), zx_utf8(r, "folder"), zx_utf8(r, "path"),
                    zx_utf8(r, "latin1")};
  ZxValue values[] = {zx_utf8(r, "read"), zx_lua_text(r, args[1]),
                      zx_lua_text(r, args[2]), args[3]};
  ZxValue wire = zx_json_stringify(r, zx_object(r, keys, values, 4));
  ZxValue reply = zx_call(r, args[0], &wire, 1);
  if (reply.type != ZX_STRING) {
    return zx_void();
  }
  ZxValue parsed = zx_json_parse(r, reply, 1);
  ZxValue result = zx_get(r, parsed, zx_utf8(r, "value"));
  if (result.type != ZX_OBJECT && result.type != ZX_ARRAY) {
    return zx_void();
  }
  ZxValue text = zx_get(r, result, zx_utf8(r, "text"));
  return text.type == ZX_STRING ? text : zx_void();
}

void zx_migrate_register(ZxRuntime *r, void *platform) {
  (void)platform;
  zx_register_native(r, "migrate.readEarlier", read_earlier);
}
