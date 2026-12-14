// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

import { useCallback, useRef, useState } from "react";
import { Marker } from "react-leaflet";
import type { Status } from "../status";
import type { Waypoint } from "./Waypoint";
import type { WaypointManager } from "./WaypointManager";
import { WaypointMarkerIcon } from "./WaypointMarkerIcon";

export function WaypointMarker({
  status,
  wp,
}: Readonly<{ status: Status; wp: Waypoint }>) {
  const wpm = status.waypointManager;

  const is_keepout = wp.group === "keepout";
  const [control_heading, isSelected] = useHeading({
    wpm,
    wp,
    enabled: !is_keepout,
  });

  const icon = WaypointMarkerIcon(wpm, wp, isSelected);
  let zindex = 0;
  let draggable = true;
  const click_function = is_keepout ? undefined : control_heading;

  if (wp.group === "robot") {
    zindex = 1000; // Use increments of 1000
    draggable = false;
  }

  if (wp.lat === null || wp.lng === null) return null;
  const marker = (
    <Marker
      position={[wp.lat, wp.lng]}
      icon={icon}
      zIndexOffset={zindex}
      draggable={draggable}
      bubblingMouseEvents={!is_keepout}
      eventHandlers={{
        dragend: (e) => {
          const latlng = e.target.getLatLng();
          wp.lat = latlng.lat;
          wp.lng = latlng.lng;
          wpm.updateWaypoint(wp);
        },
        click: click_function,
        contextmenu: is_keepout ? undefined : () => wpm.removeWaypoint(wp),
      }}
    />
  );

  return marker;
}

function useHeading({
  wpm,
  wp,
  enabled,
}: Readonly<{
  wpm: WaypointManager;
  wp: Waypoint;
  enabled: boolean;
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
    if (!enabled) return;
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
      wp.rot = Math.atan2(delta_x, -delta_y);
      wpm_ref.current.updateWaypoint(wp);
    },
    [wp],
  );

  return [control_heading, isSelected] as const;
}
