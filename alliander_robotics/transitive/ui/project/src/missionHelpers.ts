// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import { Quaternion as QuaternionLib } from "quaternion";
import type { Waypoint } from "./waypoint/waypoints";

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
  return {
    header: { frame_id: "map" },
    poses: waypoints.map((wp) => ({
      header: { frame_id: "map" },
      pose: {
        position: { latitude: wp.lat, longitude: wp.lng, altitude: 0 },
        orientation: QuaternionFromHeading(wp.rot_deg()),
      },
    })),
  };
}

export function QuaternionFromHeading(heading_deg: number | null): Quaternion {
  if (heading_deg === null) {
    return { x: 0, y: 0, z: 0, w: 0 }; // Send invalid quaternion (not a unit) when no orientation is specified
  }
  heading_deg -= 90; // Adjust for ROS east=zero
  let heading_rad = (heading_deg * Math.PI) / 180;
  heading_rad = -heading_rad; // The orientation is inverted (Z-axis up/down)
  const quaternion = QuaternionLib.fromEuler(heading_rad, 0, 0);
  return quaternion;
}

export function headingFromQuaternion(q: Quaternion): number {
  const quaternion = new QuaternionLib(q.w, q.x, q.y, q.z);
  const angles = quaternion.toEuler();
  const heading_rad = -angles[0]; // The orientation is inverted (Z-axis up/down)
  let heading_deg = (heading_rad * 180) / Math.PI;
  heading_deg += 90; // Adjust for ROS east=zero
  heading_deg = (heading_deg + 360) % 360; // Normalize to [0, 360]
  return heading_deg;
}

export function pendingWaypoints(
  waypoints: Waypoint[],
  reached: Set<number>,
): Waypoint[] {
  return waypoints.filter((wp) => !reached.has(wp.id));
}
