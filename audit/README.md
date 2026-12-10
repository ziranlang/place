# Place source review

Internal source review dated 2026-12-10 at `36c3dc5`.

The typed client sends the fixed zone request and returns the zone and numeric
coordinates. The Linux provider derives the zone from TZ or the localtime link,
reads the system zone table and converts its coordinates to degrees.

Local checks covered five Linux time-zone settings, Lua, eight Chromium request and
reply cases, and Android ARM builds linking the provider and client.

## Open findings

### PLACE-1 Coordinate accuracy depends on the host zone and table

Low severity. `client.c`, `native.c`.

The client checks scalar types, and the Linux provider derives the values from a
host-controlled zone configuration and its zone-table entries.

Use the result as approximate location data from the configured device environment.

## Scope limits

Results represent the principal city recorded in the selected time-zone table.
Verification uses controlled environment settings and example provider replies.

[Native service source](https://git.waozi.xyz/ziran/place/src/commit/36c3dc5c20ac7075e8ea77ae60b1c365e21348e5/native.c)
[Typed client source](https://git.waozi.xyz/ziran/place/src/commit/36c3dc5c20ac7075e8ea77ae60b1c365e21348e5/client.c)
