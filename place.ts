import { service } from "ziran";
import { zx_place_zone_place } from "./client.c";

/*
 * Roughly where the device is: its time zone and that zone's principal
 * city, as the system's zone table places it.
 *
 *   const place = zonePlace(); // { zone: "Europe/Berlin", latitude: 52.5, longitude: 13.37 }
 */

export interface Place {
  zone: string;
  latitude: number;
  longitude: number;
}

const host = service("place");
const readZonePlace = zx_place_zone_place as (
  transport: (request: string) => string | undefined
) => Place | undefined;

/** The time zone's city, or undefined when the zone or table is unknown. */
export function zonePlace(): Place | undefined {
  return readZonePlace(host);
}
