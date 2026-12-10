#include "zx/json.h"

static ZxValue zone_place(ZxRuntime *r, ZxValue self, const ZxValue *args,
                          size_t count) {
  (void)self;
  if (count != 1) {
    return zx_void();
  }
  ZxValue wire = zx_utf8(r, "{\"op\":\"zone\"}");
  ZxValue reply = zx_call(r, args[0], &wire, 1);
  if (reply.type != ZX_STRING) {
    return zx_void();
  }
  ZxValue parsed = zx_json_parse(r, reply, 1);
  ZxValue value = zx_get(r, parsed, zx_utf8(r, "value"));
  if (value.type != ZX_OBJECT && value.type != ZX_ARRAY) {
    return zx_void();
  }
  ZxValue keys[] = {zx_utf8(r, "zone"), zx_utf8(r, "latitude"),
                    zx_utf8(r, "longitude")};
  ZxValue values[] = {zx_get(r, value, keys[0]), zx_get(r, value, keys[1]),
                      zx_get(r, value, keys[2])};
  if (values[0].type != ZX_STRING || values[1].type != ZX_NUMBER ||
      values[2].type != ZX_NUMBER) {
    return zx_void();
  }
  return zx_object(r, keys, values, 3);
}

void zx_place_register(ZxRuntime *r, void *platform) {
  (void)platform;
  zx_register_native(r, "place.zonePlace", zone_place);
}
