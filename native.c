#include "../json/host.h"
#include "zx/runtime.h"

#include "services.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#ifdef __ANDROID__
#include <sys/system_properties.h>
#endif

static int zone_name(char *out, size_t size) {
  const char *tz = getenv("TZ");
  if (tz && *tz == ':') {
    tz++;
  }
  if (tz && *tz && *tz != '/') {
    snprintf(out, size, "%s", tz);
    return 1;
  }
#ifdef __ANDROID__
  /* Android names the device zone in a system property, as bionic reads it. */
  if (!tz || !*tz) {
    char zone[PROP_VALUE_MAX];
    if (__system_property_get("persist.sys.timezone", zone) <= 0) {
      return 0;
    }
    snprintf(out, size, "%s", zone);
    return 1;
  }
#endif
  char link[1024];
  const char *path = tz && *tz ? tz : "/etc/localtime";
  ssize_t length = readlink(path, link, sizeof link - 1);
  if (length <= 0) {
    return 0;
  }
  link[length] = 0;
  const char *at = strstr(link, "zoneinfo/");
  if (!at || !at[9]) {
    return 0;
  }
  snprintf(out, size, "%s", at + 9);
  return 1;
}

#ifndef __ANDROID__
/* File access belongs to the host; parsing belongs to the portable image. */
static ZxValue read_table(ZxRuntime *runtime, const char *path) {
  FILE *file = fopen(path, "rb");
  if (!file) {
    return zx_utf8(runtime, "");
  }
  char *data = NULL;
  size_t used = 0, capacity = 0;
  char chunk[4096];
  size_t count;
  while ((count = fread(chunk, 1, sizeof chunk, file))) {
    if (used + count + 1 > capacity) {
      capacity = (used + count + 1) * 2;
      char *next = realloc(data, capacity);
      if (!next) {
        free(data);
        fclose(file);
        return zx_void();
      }
      data = next;
    }
    memcpy(data + used, chunk, count);
    used += count;
  }
  int failed = ferror(file);
  fclose(file);
  if (failed) {
    free(data);
    return zx_void();
  }
  if (!data) {
    return zx_utf8(runtime, "");
  }
  data[used] = 0;
  ZxValue result = zx_utf8(runtime, data);
  free(data);
  return result;
}
#endif

/* Replies are raw JSON data. A value with no RFC 8259 form is a defect in
 * this provider: fail with its name instead of dropping it. */
static ZxValue place_wire(ZxRuntime *r, ZxValue data) {
  ZiranJsonHostResult written = ziran_json_host_write(r, data);
  if (written.error) {
    zx_error("place JSON data: %s", written.error);
  }
  return written.value;
}

static ZxValue call(ZxRuntime *runtime, void *state, ZxValue input) {
  (void)state;
  (void)input;
  char zone[256];
  if (!zone_name(zone, sizeof zone)) {
    return zx_utf8(runtime, "{\"missing\":true}");
  }
#ifdef __ANDROID__
  /* Android keeps no zone tables in the filesystem; use the bundled ones. */
  ZxValue bundled_keys[] = {zx_utf8(runtime, "zone"), zx_utf8(runtime, "tables")};
  ZxValue bundled_values[] = {zx_utf8(runtime, zone), zx_utf8(runtime, "bundled")};
  return place_wire(runtime, zx_object(runtime, bundled_keys, bundled_values, 2));
#else
  ZxValue keys[] = {zx_utf8(runtime, "zone"), zx_utf8(runtime, "tables"),
                    zx_utf8(runtime, "zone1970"), zx_utf8(runtime, "zoneTab")};
  ZxValue values[] = {zx_utf8(runtime, zone), zx_utf8(runtime, "system"),
                      read_table(runtime, "/usr/share/zoneinfo/zone1970.tab"),
                      read_table(runtime, "/usr/share/zoneinfo/zone.tab")};
  return place_wire(runtime, zx_object(runtime, keys, values, 4));
#endif
}

void zx_place_prepare(ZxRuntime *runtime, void *platform) {
  (void)platform;
  zx_register_service(runtime, "place", call, NULL, NULL);
}
