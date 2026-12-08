// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import L from "leaflet";
import "./Waypoint.css";

export type MarkerType = "robot" | "waypoint" | "dock";
export function WaypointMarkerIcon(
  type: MarkerType,
  heading: number | null = null,
  label: string = "",
  reached: boolean = false,
  current: boolean = false,
  selected: boolean = false,
) {
  // Define heading marker:
  const heading_unit = type === "robot" ? "deg" : "rad";
  const heading_marker =
    heading !== null
      ? `<div class="map-marker heading" style="transform: rotate(${heading}${heading_unit})"></div>`
      : "";

  // Define CSS classes:
  const class_list = ["map-marker"];
  switch (type) {
    case "robot":
      class_list.push("robot");
      break;
    case "waypoint":
      reached && class_list.push("reached");
      current && class_list.push("current");
      selected && class_list.push("selected");
      break;
    case "dock":
      selected && class_list.push("selected");
      break;
  }
  const classes = class_list.filter(Boolean).join(" ");

  // Return the Leaflet icon:
  return L.divIcon({
    className: "",
    html: `<div class="${classes}">${heading_marker}${label}</div>`,
    iconAnchor: [12, 12],
  });
}
