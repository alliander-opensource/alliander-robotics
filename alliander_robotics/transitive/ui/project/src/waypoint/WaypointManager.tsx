// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

import { useState } from "react";
import type { Waypoint, waypointGroup } from "./Waypoint";
import { readWaypointsFile } from "./waypointIO";

export interface WaypointManager {
  waypoints: Map<string, Waypoint[]>;
  addWaypoint: (waypoint: Waypoint) => void;
  getWaypoint: (group: waypointGroup, index: number) => Waypoint | null;
  getWaypoints: (group: waypointGroup) => Waypoint[];
  getPendingWaypoints: (group: waypointGroup) => Waypoint[];
  getIndex: (waypoint: Waypoint) => number;
  updateWaypoint: (waypoint: Waypoint) => void;
  reorderWaypoint: (waypoint: Waypoint, direction: "up" | "down") => void;
  removeWaypoint: (waypoint: Waypoint) => void;
  removeWaypoints: (group: waypointGroup) => void;
  loadWaypointsFromFile: (group: waypointGroup, file: File) => Promise<void>;
}

export function WaypointManager(): WaypointManager {
  const [waypoints, setWaypoints] = useState<Map<string, Waypoint[]>>(
    new Map(),
  );

  const addWaypoint = (waypoint: Waypoint) => {
    const group = waypoint.group;
    if (!group) return;
    if (!waypoints.has(group)) {
      waypoints.set(group, [] as Waypoint[]);
    }
    const group_waypoints = waypoints.get(group);
    if (!group_waypoints) return;
    group_waypoints.push(waypoint);
    setWaypoints(new Map(waypoints));
  };

  const getWaypoints = (group: waypointGroup) => {
    const group_waypoints = waypoints.get(group);
    return group_waypoints ?? [];
  };

  const getPendingWaypoints = (group: waypointGroup) => {
    const group_waypoints = getWaypoints(group);
    // TODO: Filter out waypoints that have been reached or completed.
    return group_waypoints;
  };

  const getWaypoint = (group: waypointGroup, index: number) => {
    const group_waypoints = getWaypoints(group);
    if (!group_waypoints) return null;
    if (index < 0 || index >= group_waypoints.length) return null;
    const waypoint = group_waypoints[index];
    return waypoint;
  };

  const getIndex = (waypoint: Waypoint) => {
    const group = waypoint.group;
    if (!group) return -1;
    const group_waypoints = getWaypoints(group);
    return group_waypoints.findIndex((w) => w.id === waypoint.id);
  };

  const updateWaypoint = (waypoint: Waypoint) => {
    const group = waypoint.group;
    if (!group) return;
    const group_waypoints = getWaypoints(group);
    if (!group_waypoints) return;
    const index = group_waypoints.findIndex((w) => w.id === waypoint.id);
    if (index === -1) return;
    group_waypoints[index] = waypoint;
    setWaypoints(new Map(waypoints));
  };

  const reorderWaypoint = (wp: Waypoint, direction: "up" | "down") => {
    const group = wp.group;
    if (!group) return;
    const wps = getWaypoints(group);
    if (!wps) return;
    const index = wps.findIndex((w) => w.id === wp.id);
    if (index === -1) return;
    if (direction === "up" && index > 0) {
      [wps[index - 1], wps[index]] = [wps[index], wps[index - 1]];
    } else if (direction === "down" && index < wps.length - 1) {
      [wps[index + 1], wps[index]] = [wps[index], wps[index + 1]];
    }
    setWaypoints(new Map(waypoints));
  };

  const removeWaypoints = (group: waypointGroup) => {
    if (!group) return;
    waypoints.delete(group);
    setWaypoints(new Map(waypoints));
  };

  const removeWaypoint = (waypoint: Waypoint) => {
    const group = waypoint.group;
    if (!group) return;
    const group_waypoints = getWaypoints(group);
    if (!group_waypoints) return;
    const index = group_waypoints.findIndex((w) => w.id === waypoint.id);
    if (index === -1) return;
    group_waypoints.splice(index, 1);
    setWaypoints(new Map(waypoints));
  };

  const loadWaypointsFromFile = async (group: waypointGroup, file: File) => {
    try {
      const group_waypoints = await readWaypointsFile(group, file);
      for (const wp of group_waypoints) {
        wp.group = group;
      }
      waypoints.set(group, group_waypoints);
      setWaypoints(new Map(waypoints));
    } catch (err) {
      console.error("Failed to load waypoints:", err);
    }
  };

  const WaypointManager: WaypointManager = {
    waypoints,
    addWaypoint,
    getWaypoint,
    getWaypoints,
    getPendingWaypoints,
    getIndex,
    updateWaypoint,
    reorderWaypoint,
    removeWaypoint,
    removeWaypoints,
    loadWaypointsFromFile,
  };
  return WaypointManager;
}
