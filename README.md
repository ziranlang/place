# Place

Roughly where the device is, without asking for a location: its time zone
and that zone's principal city. `zonePlace()` returns the zone name with the
city's latitude and longitude in degrees, or `undefined` when either is
unknown:

```ts
import { zonePlace } from "../../modules/place/place";

const place = zonePlace(); // { zone: "Europe/Berlin", latitude: 52.5, longitude: 13.37 }
```

On Linux the service uses `TZ` or the target of `/etc/localtime` and reads the
system zone tables. On the web it uses `Intl.DateTimeFormat` and reads bundled
IANA zone tables. Both use the same C parser and return the coordinates listed
for that zone. The browser tables come from the public-domain IANA tzdata
2026f release. [IANA Time Zone Database](https://www.iana.org/time-zones)
