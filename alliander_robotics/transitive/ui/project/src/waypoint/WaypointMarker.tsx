// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

import { useCallback, useRef, useState } from "react";
import { Marker } from "react-leaflet";
import type { StatusInterface } from "../status";
import type { Waypoint } from "./Waypoint";
import type { WaypointManager } from "./WaypointManager";
import { WaypointMarkerIcon } from "./WaypointMarkerIcon";

export function WaypointMarker({
  status,
  waypoint,
}: Readonly<{
  status: StatusInterface;
  waypoint: Waypoint;
}>) {
  const wpm = status.waypointManager;
  const [control_heading, isSelected] = useHeading({
    wpm: wpm,
    wp: waypoint,
  });

  const index = wpm.getIndex(waypoint);
  let label = "";
  let click_function: (() => void) | undefined;

  switch (waypoint.group) {
    case "dock":
      label = "🏠";
      click_function = control_heading;
      break;
    case "route":
      label = `${index}`;
      click_function = control_heading;
      break;
  }

  const icon = WaypointMarkerIcon(
    "dock",
    waypoint.rot,
    label,
    false,
    false,
    isSelected,
  );

  const marker = (
    <Marker
      position={[waypoint.lat, waypoint.lng]}
      icon={icon}
      draggable
      eventHandlers={{
        dragend: (e) => {
          const latlng = e.target.getLatLng();
          waypoint.lat = latlng.lat;
          waypoint.lng = latlng.lng;
          wpm.updateWaypoint(waypoint);
        },
        click: click_function,
        contextmenu: () => wpm.removeWaypoint(waypoint),
      }}
    />
  );

  return marker;
}

function useHeading({
  wpm,
  wp,
}: Readonly<{
  wpm: WaypointManager;
  wp: Waypoint;
}>) {
  const [isSelected, setSelected] = useState(false);
  const markerPosition = useRef<[number, number] | null>(null);
  const wpm_ref = useRef(wpm);

  function start_mouse_tracking() {
    markerPosition.current = null;
    window.addEventListener("mousemove", handle_mouse_movement);
  }

  function stop_mouse_tracking() {
    window.removeEventListener("mousemove", handle_mouse_movement);
  }

  function control_heading() {
    setSelected(!isSelected);
    if (isSelected) {
      stop_mouse_tracking();
    } else {
      start_mouse_tracking();
    }
  }

  const handle_mouse_movement = useCallback(
    (event: MouseEvent) => {
      markerPosition.current ??= [event.clientX, event.clientY];
      const delta_x = event.clientX - markerPosition.current[0];
      const delta_y = event.clientY - markerPosition.current[1];

      wp.setRotation(Math.atan2(delta_x, -delta_y));
      wpm_ref.current.updateWaypoint(wp);
    },
    [wp],
  );

  return [control_heading, isSelected] as const;
}
