#include <string.h>
#include <ziran_value.h>

#include "tzdb/tables.h"

static zx_value field(zx_value value, const char *name) {
  return zxv_get(value, zxv_string(name));
}

/* Native tables arrive as ZX strings; browser tables are image data. */
static int unit(zx_value text, const char *data, int at) {
  return data ? (unsigned char)data[at] : (int)zxv_char_code(text, at);
}

static int matches(zx_value zone, zx_value text, const char *data, int start, int end) {
  if (zxv_length(zone) != end - start) {
    return 0;
  }
  for (int at = start; at < end; at++) {
    if (unit(text, data, at) != (int)zxv_char_code(zone, at - start)) {
      return 0;
    }
  }
  return 1;
}

/* Signed DDMM[SS] or DDDMM[SS], exactly as the IANA table stores it. */
static double degrees(zx_value text, const char *data, int start, int end, int digits) {
  double parts[3] = {0, 0, 0};
  int at = start + 1;
  for (int part = 0; part < 3 && at < end; part++) {
    int count = part == 0 ? digits : 2;
    for (int i = 0; i < count; i++) {
      parts[part] = parts[part] * 10 + unit(text, data, at++) - '0';
    }
  }
  double result = parts[0] + parts[1] / 60 + parts[2] / 3600;
  return unit(text, data, start) == '-' ? -result : result;
}

static int valid_degrees(zx_value text, const char *data, int start, int end,
                         int digits) {
  int length = end - start;
  if ((length != digits + 3 && length != digits + 5) ||
      (unit(text, data, start) != '+' && unit(text, data, start) != '-')) {
    return 0;
  }
  for (int at = start + 1; at < end; at++) {
    int code = unit(text, data, at);
    if (code < '0' || code > '9') {
      return 0;
    }
  }
  return 1;
}

static zx_value table_place(zx_value zone, zx_value text, const char *data) {
  int length = data ? (int)strlen(data) : (int)zxv_length(text);
  for (int start = 0; start < length;) {
    int end = start;
    while (end < length && unit(text, data, end) != '\n') {
      end++;
    }
    int first = start;
    while (first < end && unit(text, data, first) != '\t') {
      first++;
    }
    int second = first + 1;
    while (second < end && unit(text, data, second) != '\t') {
      second++;
    }
    int name_end = second + 1;
    while (name_end < end && unit(text, data, name_end) != '\t' &&
           unit(text, data, name_end) != '\r') {
      name_end++;
    }
    if (unit(text, data, start) != '#' && second < end &&
        matches(zone, text, data, second + 1, name_end)) {
      int split = first + 2;
      while (split < second && unit(text, data, split) != '+' &&
             unit(text, data, split) != '-') {
        split++;
      }
      if (!valid_degrees(text, data, first + 1, split, 2) ||
          !valid_degrees(text, data, split, second, 3)) {
        return zxv_undefined();
      }
      zx_value result = zxv_object();
      zxv_set(result, zxv_string("zone"), zone);
      zxv_set(result, zxv_string("latitude"),
              zxv_number(degrees(text, data, first + 1, split, 2)));
      zxv_set(result, zxv_string("longitude"),
              zxv_number(degrees(text, data, split, second, 3)));
      return result;
    }
    start = end + 1;
  }
  return zxv_undefined();
}

static int space(int code) {
  return code == ' ' || code == '\t' || code == '\r' || code == '\n';
}

static zx_value alias_target(zx_value zone) {
  int length = (int)strlen(zone_links);
  for (int start = 0; start < length;) {
    int end = start;
    while (end < length && zone_links[end] != '\n') {
      end++;
    }
    int target = start + 4;
    while (target < end && space(zone_links[target])) {
      target++;
    }
    int target_end = target;
    while (target_end < end && !space(zone_links[target_end])) {
      target_end++;
    }
    int alias = target_end;
    while (alias < end && space(zone_links[alias])) {
      alias++;
    }
    int alias_end = alias;
    while (alias_end < end && !space(zone_links[alias_end])) {
      alias_end++;
    }
    if (matches(zone, zxv_undefined(), zone_links, alias, alias_end)) {
      zx_value result = zxv_string("");
      for (int at = target; at < target_end; at++) {
        result = zxv_concat(result, zxv_char(zone_links[at]));
      }
      return result;
    }
    start = end + 1;
  }
  return zxv_undefined();
}

static zx_value browser_place(zx_value zone) {
  zx_value result = table_place(zone, zxv_undefined(), zone1970_table);
  if (zxv_equal(result, zxv_undefined())) {
    result = table_place(zone, zxv_undefined(), zone_table);
  }
  if (zxv_equal(result, zxv_undefined())) {
    zx_value target = alias_target(zone);
    if (zxv_is_string(target)) {
      result = table_place(target, zxv_undefined(), zone1970_table);
      if (zxv_equal(result, zxv_undefined())) {
        result = table_place(target, zxv_undefined(), zone_table);
      }
      if (!zxv_equal(result, zxv_undefined())) {
        zxv_set(result, zxv_string("zone"), zone);
      }
    }
  }
  return result;
}

zx_value zx_place_zone_place(zx_value transport) {
  zx_value reply = zxv_call1(transport, zxv_string("{\"op\":\"zone\"}"));
  if (!zxv_is_string(reply)) {
    return zxv_undefined();
  }
  zx_value value = field(zxv_json_parse_safe(reply), "value");
  zx_value zone = field(value, "zone");
  if (!zxv_is_string(zone)) {
    return zxv_undefined();
  }
  zx_value mode = field(value, "tables");
  if (zxv_equal(mode, zxv_string("bundled"))) {
    return browser_place(zone);
  }
  if (!zxv_equal(mode, zxv_string("system"))) {
    return zxv_undefined();
  }
  zx_value first = field(value, "zone1970");
  zx_value second = field(value, "zoneTab");
  if (!zxv_is_string(first) || !zxv_is_string(second)) {
    return zxv_undefined();
  }
  zx_value result = table_place(zone, first, 0);
  return zxv_equal(result, zxv_undefined()) ? table_place(zone, second, 0) : result;
}
