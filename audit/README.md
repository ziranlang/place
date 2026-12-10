# Place source review

Internal source review dated 2026-12-10 at `a5f3013`.

The typed client sends the fixed zone request and returns the zone and numeric
coordinates. Linux reads the configured zone and system tables. The browser
gets the zone from `Intl.DateTimeFormat` and uses bundled IANA tables. Both
providers use the same C parser. The browser also resolves IANA aliases using
the bundled `backward` table.

The current providers returned Asunción on Linux and matched five configured
zones in Chromium, including the Kathmandu and Kolkata aliases. Chromium
returned no city for UTC.

## Open findings

### PLACE-1 Coordinate accuracy depends on the host zone and table

Low severity. `client.c`, `native.c`.

The client checks scalar types. The providers use the configured zone and its
zone-table entry. A device can be physically far from that recorded city.

Use the result as approximate location data from the configured device environment.

## Scope limits

The result represents a city in the selected time-zone table. The browser
verification used controlled Chromium settings. The current check covers
Linux and Chromium.

[Native service source](https://git.waozi.xyz/ziran/place/src/commit/a5f30134ee9de954b908c84e77389938946a5ab0/native.c)
[Browser adapter](https://git.waozi.xyz/ziran/place/src/commit/a5f30134ee9de954b908c84e77389938946a5ab0/web.js)
[IANA time-zone database](https://www.iana.org/time-zones)
