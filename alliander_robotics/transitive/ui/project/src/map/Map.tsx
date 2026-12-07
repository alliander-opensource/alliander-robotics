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
import type { useWaypoints } from "../waypoint/useWaypoints";
import { WaypointMarker } from "../waypoint/Waypoint";
import { markerIcon } from "./Icons";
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
  wp,
}: Readonly<{
  status: StatusInterface;
  ros: Ros;
  wp: ReturnType<typeof useWaypoints>;
}>) {
  // Route and plan:
  const route: [number, number][] = wp.waypoints.map((w) => [w.lat, w.lng]);
  const plan = ros.subscriptions.plan;

  // Robot:
  const position = ros.subscriptions.position;
  const icon_robot = useMemo(
    () => markerIcon("robot", ros.subscriptions.heading),
    [ros.subscriptions.heading],
  );
  const marker_robot = position ? (
    <Marker position={position} icon={icon_robot} pane={ROBOT_PANE} />
  ) : null;

  // Dock:
  const marker_dock = status.dock ? <Marker position={status.dock} /> : null;

  // Map click handler:
  const onClick = (lat: number, lng: number) => {
    if (status.panel === "waypoints") {
      wp.onAdd(lat, lng);
    } else if (status.panel === "dock") {
      status.setDock([lat, lng]);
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
      {route.length > 1 && <Polyline positions={route} />}
      {plan && <Polyline positions={plan} color="rgb(25, 255, 0)" />}
      {wp.waypoints.map((w, i) => (
        <WaypointMarker key={w.id} index={i} waypoint={w} waypoints={wp} />
      ))}
      {marker_robot}
      {marker_dock}
      <ClickToAdd onAdd={onClick} />
      <Controls position={position} />
    </MapContainer>
  );

  return <div className="map">{map}</div>;
}
