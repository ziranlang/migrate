#include <ziran_value.h>

zx_value migrate_read_earlier(zx_value folder, zx_value path, zx_value latin1) {
  zx_value request = zxv_object();
  zxv_set(request, zxv_string("op"), zxv_string("read"));
  zxv_set(request, zxv_string("folder"), folder);
  zxv_set(request, zxv_string("path"), path);
  zxv_set(request, zxv_string("latin1"), latin1);

  zx_value reply = zxv_call1(zxv_service("migrate"), zxv_json_stringify(request));
  if (!zxv_is_string(reply)) {
    return zxv_undefined();
  }
  zx_value parsed = zxv_json_parse_safe(reply);
  zx_value result = zxv_get(parsed, zxv_string("value"));
  if (!zxv_equal(zxv_typeof(result), zxv_string("object")) ||
      zxv_equal(result, zxv_null()) || zxv_is_array(result)) {
    return zxv_undefined();
  }
  zx_value text = zxv_get(result, zxv_string("text"));
  if (zxv_is_string(text)) {
    return text;
  }
  return zxv_undefined();
}
