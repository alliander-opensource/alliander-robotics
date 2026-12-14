// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import { Quaternion as QuaternionLib } from "quaternion";
import type { Waypoint } from "./waypoint/Waypoint";

export type Device = "simulation" | "lynx" | "panther" | "none";
export type Camera = "zed" | "realsense" | "none";

interface GeoPoint {
  latitude: number;
  longitude: number;
  altitude: number;
}

interface Quaternion {
  x: number;
  y: number;
  z: number;
  w: number;
}

interface GeoPoseStamped {
  header: { frame_id: string };
  pose: {
    position: GeoPoint;
    orientation: Quaternion;
  };
}

interface GeoPath {
  header: { frame_id: string };
  poses: GeoPoseStamped[];
}

interface Quaternion {
  x: number;
  y: number;
  z: number;
  w: number;
}

export interface TriggerResponse {
  success: boolean;
  message: string;
}

export function toGeoPath(waypoints: Waypoint[]): GeoPath {
  const geopath: GeoPath = {} as GeoPath;
  geopath.header = { frame_id: "map" };
  geopath.poses = [];
  for (const wp of waypoints) {
    if (!wp.lat || !wp.lng) continue;
    const geoposestamped: GeoPoseStamped = {
      header: { frame_id: "map" },
      pose: {
        position: { latitude: wp.lat, longitude: wp.lng, altitude: 0 },
        orientation: QuaternionFromHeading(wp.rot),
      },
    };
    geopath.poses.push(geoposestamped);
  }
  return geopath;
}

export function QuaternionFromHeading(heading_rad: number | null): Quaternion {
  if (heading_rad === null) {
    return { x: 0, y: 0, z: 0, w: 0 }; // Send invalid quaternion (not a unit) when no orientation is specified
  }
  heading_rad -= Math.PI / 2; // Adjust for ROS east=zero
  heading_rad = -heading_rad; // The orientation is inverted (Z-axis up/down)
  const quaternion = QuaternionLib.fromEuler(heading_rad, 0, 0);
  return quaternion;
}

export function headingFromQuaternion(q: Quaternion): number {
  const quaternion = new QuaternionLib(q.w, q.x, q.y, q.z);
  const angles = quaternion.toEuler();
  let heading_rad = -angles[0]; // The orientation is inverted (Z-axis up/down)
  heading_rad += Math.PI / 2; // Adjust for ROS east=zero
  return heading_rad;
}
