# Place

Roughly where the device is, without asking for a location: its time zone
and that zone's principal city. `zonePlace()` returns the zone name with the
city's latitude and longitude in degrees, or `undefined` when either is
unknown:

```ts
import { zonePlace } from "../../modules/place/place";

const place = zonePlace(); // { zone: "Europe/Berlin", latitude: 52.5, longitude: 13.37 }
```

Good enough for weather or daylight, no finer than a city. On Linux the
native `place` service takes the zone from `TZ`, otherwise from the target of
`/etc/localtime`, and looks it up in `/usr/share/zoneinfo/zone1970.tab`
(falling back to `zone.tab`). Browser and Android hosts are not implemented
yet.
