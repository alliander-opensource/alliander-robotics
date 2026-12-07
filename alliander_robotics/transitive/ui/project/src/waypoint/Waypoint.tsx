// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

import { useCallback, useMemo, useRef, useState } from "react";
import { Marker } from "react-leaflet";
import { markerIcon } from "../map/Icons";
import type { useWaypoints } from "./useWaypoints";
import type { Waypoint } from "./waypoints";

export function WaypointMarker({
  index,
  waypoint: wp,
  waypoints,
}: Readonly<{
  index: number;
  waypoint: Waypoint;
  waypoints: ReturnType<typeof useWaypoints>;
}>) {
  const [isSelected, setSelected] = useState(false);

  const markerPosition = useRef<[number, number] | null>(null);
  const onRotateRef = useRef(waypoints.onRotate);

  const icon = useMemo(
    () =>
      markerIcon("waypoint", wp.rot, index, wp.reached, wp.current, isSelected),
    [wp.rot, index, wp.reached, wp.current, isSelected],
  );
  const position = useMemo<[number, number]>(
    () => [wp.lat, wp.lng],
    [wp.lat, wp.lng],
  );

  const handle_mouse_movement = useCallback(
    (event: MouseEvent) => {
      markerPosition.current ??= [event.clientX, event.clientY];
      const delta_x = event.clientX - markerPosition.current[0];
      const delta_y = event.clientY - markerPosition.current[1];
      const rot = Math.atan2(delta_x, -delta_y);
      onRotateRef.current(wp.id, rot);
    },
    [wp.id],
  );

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

  return (
    <Marker
      position={position}
      icon={icon}
      draggable
      eventHandlers={{
        dragend: (e) => {
          const latlng = e.target.getLatLng();
          waypoints.onMove(wp.id, latlng.lat, latlng.lng);
        },
        click: () => control_heading(),
        contextmenu: () => waypoints.onRemove(wp.id),
      }}
    />
  );
}
