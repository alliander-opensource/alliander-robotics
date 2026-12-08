// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import HomeIcon from "@mui/icons-material/Home";
import MyLocationIcon from "@mui/icons-material/MyLocation";
import Button from "@mui/material/Button";
import L from "leaflet";
import "leaflet/dist/leaflet.css";
import { useEffect, useMemo, useRef } from "react";
import {
  MapContainer,
  Marker,
  Polyline,
  TileLayer,
  useMap,
  useMapEvents,
} from "react-leaflet";
import type { Ros } from "../ros/ros";
import type { StatusInterface } from "../status";
import { Waypoint } from "../waypoint/Waypoint";
import { WaypointMarker } from "../waypoint/WaypointMarker";
import { WaypointMarkerIcon } from "../waypoint/WaypointMarkerIcon";
import "./Map.css";

const HOME: [number, number] = [52.06, 5.38];
const ZOOM: number = 7;
const MAX_ZOOM = 20;
const ROBOT_PANE = "robotPane";

function RobotPane() {
  const map = useMap();
  if (!map.getPane(ROBOT_PANE)) {
    // tooltip z-index (650) is above markers (waypoints) but below pop-ups
    map.createPane(ROBOT_PANE).classList.add("leaflet-tooltip-pane");
  }
  return null;
}

function ClickToAdd({ onAdd }: { onAdd: (lat: number, lng: number) => void }) {
  useMapEvents({
    click: (e) => onAdd(e.latlng.lat, e.latlng.lng),
  });
  return null;
}

function Controls({
  position,
}: Readonly<{ position?: [number, number] | null }>) {
  const map = useMap();
  const controlsRef = useRef<HTMLDivElement>(null);

  useEffect(() => {
    if (controlsRef.current) {
      L.DomEvent.disableClickPropagation(controlsRef.current);
    }
  }, []);

  function home() {
    map.setView(HOME, ZOOM);
  }

  function robot() {
    if (position) {
      map.setView(position, MAX_ZOOM);
    }
  }

  return (
    <div
      ref={controlsRef}
      className="leaflet-bottom leaflet-left leaflet-control controls"
    >
      <Button variant="contained" onClick={home}>
        <HomeIcon />
      </Button>
      <Button variant="contained" onClick={robot}>
        <MyLocationIcon />
      </Button>
    </div>
  );
}

export function MapComponent({
  status,
  ros,
}: Readonly<{
  status: StatusInterface;
  ros: Ros;
}>) {
  const wpm = status.waypointManager;

  // Plan:
  const plan = (
    <Polyline
      positions={ros.subscriptions.plan ?? []}
      color="rgb(25, 255, 0)"
    />
  );

  // Robot:
  const position = ros.subscriptions.position;
  const icon_robot = useMemo(
    () => WaypointMarkerIcon("robot", ros.subscriptions.heading),
    [ros.subscriptions.heading],
  );
  const robot_marker = position ? (
    <Marker position={position} icon={icon_robot} pane={ROBOT_PANE} />
  ) : null;

  // Dock:
  const dock_waypoint = wpm.getWaypoint("dock", 0);
  const dock_marker = dock_waypoint ? (
    <WaypointMarker status={status} waypoint={dock_waypoint} />
  ) : null;

  // Route:
  const route_waypoints = wpm.getWaypoints("route");
  const route_markers = route_waypoints.map((wp) => (
    <WaypointMarker key={wp.id} status={status} waypoint={wp} />
  ));
  const route_polyline = (
    <Polyline positions={route_waypoints.map((w) => [w.lat, w.lng])} />
  );

  // Map click handler:
  const onClick = (lat: number, lng: number) => {
    if (status.panel === "waypoints") {
      wpm.addWaypoint(new Waypoint(lat, lng, null, "route"));
    } else if (status.panel === "dock") {
      if (!wpm.getWaypoint("dock", 0)) {
        wpm.addWaypoint(new Waypoint(lat, lng, null, "dock"));
      }
    }
  };

  const map = (
    <MapContainer center={position ?? HOME} zoom={ZOOM} maxZoom={MAX_ZOOM}>
      <TileLayer
        attribution='&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors'
        url="https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png"
        maxNativeZoom={18}
        maxZoom={MAX_ZOOM}
      />
      <RobotPane />
      {plan}
      {route_markers}
      {route_polyline}
      {robot_marker}
      {dock_marker}
      <ClickToAdd onAdd={onClick} />
      <Controls position={position} />
    </MapContainer>
  );

  return <div className="map">{map}</div>;
}
