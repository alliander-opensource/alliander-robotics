// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import HomeIcon from "@mui/icons-material/Home";
import MyLocationIcon from "@mui/icons-material/MyLocation";
import Button from "@mui/material/Button";
import L from "leaflet";
import "leaflet/dist/leaflet.css";
import { useEffect, useRef } from "react";
import {
  MapContainer,
  Polygon,
  Polyline,
  TileLayer,
  useMap,
  useMapEvents,
} from "react-leaflet";
import type { Ros } from "../ros/ros";
import type { Status } from "../status";
import { Waypoint } from "../waypoint/Waypoint";
import { WaypointMarker } from "../waypoint/WaypointMarker";
import "./Map.css";

const HOME: [number, number] = [52.06, 5.38];
const ZOOM: number = 7;
const MAX_ZOOM = 20;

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
  status: Status;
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
  const robot_waypoint = wpm.getWaypoint("robot", 0);
  const robot_marker = robot_waypoint ? (
    <WaypointMarker status={status} wp={robot_waypoint} />
  ) : null;
  const robot_position: [number, number] | null =
    robot_waypoint?.lat != null && robot_waypoint?.lng != null
      ? [robot_waypoint.lat, robot_waypoint.lng]
      : null;

  // Dock:
  const dock_waypoint = wpm.getWaypoint("dock", 0);
  const dock_marker = dock_waypoint ? (
    <WaypointMarker status={status} wp={dock_waypoint} />
  ) : null;

  // Route:
  const route_waypoints = wpm.getWaypoints("route");
  const route_markers = route_waypoints.map((wp) => (
    <WaypointMarker key={wp.id} status={status} wp={wp} />
  ));
  const route_positions: [number, number][] = [];
  for (const wp of route_waypoints) {
    if (!wp.lat || !wp.lng) continue;
    route_positions.push([wp.lat, wp.lng]);
  }
  const route_polyline = <Polyline positions={route_positions} />;

  // Keepout:
  const keepout_waypoints = wpm.getWaypoints("keepout");
  const keepout_markers = keepout_waypoints.map((wp) => (
    <WaypointMarker key={wp.id} status={status} wp={wp} />
  ));
  const keepout_positions: [number, number][] = [];
  for (const wp of keepout_waypoints) {
    if (!wp.lat || !wp.lng) continue;
    keepout_positions.push([wp.lat, wp.lng]);
  }
  let keepout_polygon = null;
  if (keepout_positions.length >= 3) {
    keepout_polygon = (
      <Polygon
        positions={keepout_positions}
        pathOptions={{ color: "#ce13be", fillRule: "nonzero" }}
      />
    );
  } else if (keepout_positions.length >= 2) {
    keepout_polygon = (
      <Polyline
        positions={keepout_positions}
        pathOptions={{ color: "#ce13be", fillRule: "nonzero" }}
      />
    );
  }

  // Map click handler:
  const onClick = (lat: number, lng: number) => {
    if (status.panel === "route") {
      wpm.addWaypoint(new Waypoint("route", lat, lng));
    } else if (status.panel === "keepout") {
      wpm.addWaypoint(new Waypoint("keepout", lat, lng));
    } else if (status.panel === "dock") {
      if (!wpm.getWaypoint("dock", 0)) {
        wpm.addWaypoint(new Waypoint("dock", lat, lng));
      }
    }
  };

  const map = (
    <MapContainer
      center={robot_position ?? HOME}
      zoom={ZOOM}
      maxZoom={MAX_ZOOM}
    >
      <TileLayer
        attribution='&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors'
        url="https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png"
        maxNativeZoom={18}
        maxZoom={MAX_ZOOM}
      />
      {plan}
      {route_markers}
      {route_polyline}
      {robot_marker}
      {dock_marker}
      {keepout_markers}
      {keepout_polygon}
      <ClickToAdd onAdd={onClick} />
      <Controls position={robot_position} />
    </MapContainer>
  );

  return <div className="map">{map}</div>;
}
