// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import L from "leaflet";
import type { Waypoint } from "./Waypoint";
import "./Waypoint.css";
import type { WaypointManager } from "./WaypointManager";

export function WaypointMarkerIcon(
  wpm: WaypointManager,
  wp: Waypoint,
  selected: boolean,
) {
  const class_list = ["waypoint-marker"];
  selected && class_list.push("selected");
  let label = "";

  switch (wp.group) {
    case "robot":
      class_list.push("robot");
      break;
    case "route":
      label = `${wpm.getIndex(wp)}`;
      break;
    case "keepout":
      class_list.push("keepout");
      break;
    case "dock":
      label = "🏠";
      break;
  }

  const classes = class_list.filter(Boolean).join(" ");
  const heading = wp.rot;
  const heading_marker =
    heading !== null
      ? `<div class="waypoint-marker heading" style="transform: rotate(${heading}rad)"></div>`
      : "";

  // Return the Leaflet icon:
  return L.divIcon({
    className: "",
    html: `<div class="${classes}">${heading_marker}${label}</div>`,
    iconAnchor: [12, 12],
  });
}
