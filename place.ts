import { parseJson } from "ziran";
import { service } from "ziran/host";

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

/** The time zone's city, or undefined when the zone or table is unknown. */
export function zonePlace(): Place | undefined {
  const reply = host(JSON.stringify({ op: "zone" }));
  if (reply === undefined) {
    return undefined;
  }
  const parsed = parseJson(reply);
  if (!parsed.ok || typeof parsed.value !== "object" || parsed.value === null) {
    return undefined;
  }
  const value = parsed.value as Record<string, unknown>;
  if (
    typeof value.zone !== "string" ||
    typeof value.latitude !== "number" ||
    typeof value.longitude !== "number"
  ) {
    return undefined;
  }
  return { zone: value.zone, latitude: value.latitude, longitude: value.longitude };
}
