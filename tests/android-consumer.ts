// A program that asks for the device's place, so its Android build links place.
import { print } from "ziran";
import { zonePlace } from "../place";

const place = zonePlace();
print(place ? "placed" : "no place");
