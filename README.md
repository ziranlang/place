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
system zone tables. On Android it uses `TZ` or the `persist.sys.timezone`
property and, like the web, the IANA lookup data in the portable image. On the
web the host supplies `Intl.DateTimeFormat` and the portable image contains the
IANA lookup data. The same C parser runs from `.zx`
on both runners and returns the coordinates listed for that zone. The browser tables come from the public-domain IANA tzdata
2026f release. [IANA Time Zone Database](https://www.iana.org/time-zones)

The package ships the compiled image and its type declarations. The native host
source only accesses the operating system; the browser host needs no WebAssembly.
After updating the IANA files, regenerate the embedded data with
`python3 tzdb/generate.py` and format `tzdb/tables.h`.
