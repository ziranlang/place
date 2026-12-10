#include "zx/json.h"
#include "zx/runtime.h"

#ifdef __EMSCRIPTEN__
#include "platform/web/service.h"
#else
#include "services.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/*
 * The device time zone and its principal city from the IANA zone tables, to
 * whole arc minutes or seconds as the table gives them.
 */

#ifdef __EMSCRIPTEN__
static const char *const TABLES[] = {"/ziran/place/zone1970.tab",
                                     "/ziran/place/zone.tab"};
extern int zx_place_web_zone(char *out, size_t size);

static int zone_name(char *out, size_t size) {
  return zx_place_web_zone(out, size);
}

static int zone_link(const char *zone, char target[256]) {
  FILE *file = fopen("/ziran/place/backward", "r");
  if (!file) {
    return 0;
  }
  char line[512], alias[256];
  int found = 0;
  while (fgets(line, sizeof line, file)) {
    if (sscanf(line, "Link %255s %255s", target, alias) == 2 && !strcmp(zone, alias)) {
      found = 1;
      break;
    }
  }
  fclose(file);
  return found;
}
#else
static const char *const TABLES[] = {"/usr/share/zoneinfo/zone1970.tab",
                                     "/usr/share/zoneinfo/zone.tab"};

static int zone_name(char *out, size_t size) {
  const char *tz = getenv("TZ");
  if (tz && *tz == ':') {
    tz++;
  }
  if (tz && *tz && *tz != '/') {
    snprintf(out, size, "%s", tz);
    return 1;
  }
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
#endif

/* "+DDMM", "+DDMMSS", "-DDDMM" or "-DDDMMSS" as degrees. */
static int degrees(const char *text, size_t length, int digits, double *out) {
  if ((length != (size_t)(1 + digits + 2) && length != (size_t)(1 + digits + 4)) ||
      (text[0] != '+' && text[0] != '-')) {
    return 0;
  }
  double parts[3] = {0, 0, 0};
  size_t at = 1;
  for (int part = 0; part < 3 && at < length; part++) {
    int count = part == 0 ? digits : 2;
    for (int i = 0; i < count; i++) {
      if (text[at + i] < '0' || text[at + i] > '9') {
        return 0;
      }
      parts[part] = parts[part] * 10 + (text[at + i] - '0');
    }
    at += (size_t)count;
  }
  double value = parts[0] + parts[1] / 60 + parts[2] / 3600;
  *out = text[0] == '-' ? -value : value;
  return 1;
}

static int zone_place(const char *zone, double *latitude, double *longitude) {
  for (size_t t = 0; t < sizeof TABLES / sizeof *TABLES; t++) {
    FILE *file = fopen(TABLES[t], "r");
    if (!file) {
      continue;
    }
    char line[512];
    while (fgets(line, sizeof line, file)) {
      if (line[0] == '#') {
        continue;
      }
      char *first = strchr(line, '\t');
      char *second = first ? strchr(first + 1, '\t') : NULL;
      if (!second) {
        continue;
      }
      char *name = second + 1;
      name[strcspn(name, "\t\r\n")] = 0;
      if (strcmp(name, zone)) {
        continue;
      }
      char *coordinates = first + 1;
      size_t length = (size_t)(second - coordinates);
      size_t split = 1;
      while (split < length && coordinates[split] != '+' && coordinates[split] != '-') {
        split++;
      }
      int ok = degrees(coordinates, split, 2, latitude) &&
               degrees(coordinates + split, length - split, 3, longitude);
      fclose(file);
      return ok;
    }
    fclose(file);
  }
  return 0;
}

static ZxValue call(ZxRuntime *runtime, void *state, ZxValue input) {
  (void)state;
  (void)input;
  char zone[256];
  double latitude, longitude;
  if (!zone_name(zone, sizeof zone)) {
    return zx_utf8(runtime, "{\"missing\":true}");
  }
  int found = zone_place(zone, &latitude, &longitude);
#ifdef __EMSCRIPTEN__
  if (!found) {
    // Browsers may report an IANA link, for example Asia/Katmandu.
    char target[256];
    found = zone_link(zone, target) && zone_place(target, &latitude, &longitude);
  }
#endif
  if (!found) {
    return zx_utf8(runtime, "{\"missing\":true}");
  }
  ZxValue keys[] = {zx_utf8(runtime, "zone"), zx_utf8(runtime, "latitude"),
                    zx_utf8(runtime, "longitude")};
  ZxValue values[] = {zx_utf8(runtime, zone), zx_number(latitude),
                      zx_number(longitude)};
  return zx_json_stringify(runtime, zx_object(runtime, keys, values, 3));
}

#ifdef __EMSCRIPTEN__
static ptrdiff_t call_web(void *state, ptrdiff_t length, const uint16_t **response) {
  if (length < 0) {
    return -1;
  }
  ZxValue reply = call(state, NULL, zx_void());
  *response = reply.heap->text;
  return reply.heap->length;
}
#endif

void zx_place_prepare(ZxRuntime *runtime, void *platform) {
  (void)platform;
#ifdef __EMSCRIPTEN__
  zx_web_register_service("place", call_web, NULL, runtime);
#else
  zx_register_service(runtime, "place", call, NULL, NULL);
#endif
}
