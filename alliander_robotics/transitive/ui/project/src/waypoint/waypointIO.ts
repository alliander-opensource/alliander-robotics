// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

import { Waypoint, type waypointGroup } from "./Waypoint";

export function serializeWaypoints(waypoints: Waypoint[]): string {
  return JSON.stringify(
    waypoints.map(({ lat, lng, rot }) => ({ lat, lng, rot })),
    null,
    2,
  );
}

export function parseWaypoints(group: waypointGroup, json: string): Waypoint[] {
  const raw: unknown = JSON.parse(json);
  if (!Array.isArray(raw)) {
    throw new TypeError("Invalid waypoints file: expected an array");
  }
  return raw.map((entry) => {
    const { lat, lng, rot } = entry ?? {};
    if (typeof lat !== "number" || typeof lng !== "number") {
      throw new TypeError(
        "Invalid waypoints file: each entry needs numeric lat/lng",
      );
    }
    return new Waypoint(group, lat, lng, rot);
  });
}

export function downloadWaypoints(
  waypoints: Waypoint[],
  filename = "waypoints.json",
): void {
  const blob = new Blob([serializeWaypoints(waypoints)], {
    type: "application/json",
  });
  const url = URL.createObjectURL(blob);
  try {
    const link = document.createElement("a");
    link.href = url;
    link.download = filename;
    link.click();
  } finally {
    URL.revokeObjectURL(url);
  }
}

export async function readWaypointsFile(
  group: waypointGroup,
  file: File,
): Promise<Waypoint[]> {
  const text = await file.text();
  return parseWaypoints(group, text);
}
