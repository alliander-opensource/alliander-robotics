// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import { useEffect, useState } from "react";
import type { useRos } from "../ros/ros";
import type { Status } from "../status";
import { downloadWaypoints, readWaypointsFile } from "./waypointIO";
import {
  addWaypoint,
  clearWaypoints,
  moveWaypoint,
  removeWaypoint,
  reorderWaypoint,
  Waypoint,
} from "./waypoints";

export function useWaypoints(ros: ReturnType<typeof useRos>, status: Status) {
  const [waypoints, setWaypoints] = useState<Waypoint[]>([]);
  const reachedCount = ros.subscriptions.reachedCount;

  useEffect(() => {
    for (let n = 0; n < waypoints.length; n++) {
      if (status.mission === "idle") {
        waypoints[n].setReached(false);
        continue;
      }
      waypoints[n].setReached(n < reachedCount);
      waypoints[n].setCurrent(n === reachedCount);
    }
  }, [reachedCount, waypoints, status.mission]);

  const pendingWaypoints = () => {
    return waypoints.filter((w) => !w.reached);
  };

  const onAdd = (lat: number, lng: number) => {
    setWaypoints((wps) => addWaypoint(wps, lat, lng));
  };
  const onRemove = (id: number) => {
    setWaypoints((wps) => removeWaypoint(wps, id));
  };
  const onMove = (id: number, lat: number, lng: number) => {
    setWaypoints((wps) => moveWaypoint(wps, id, lat, lng));
  };
  const onRotate = (id: number, rot: number) => {
    setWaypoints((wps) =>
      wps.map((w) => (w.id === id ? new Waypoint(w.id, w.lat, w.lng, rot) : w)),
    );
  };
  const onReorder = (id: number, direction: "up" | "down") => {
    setWaypoints((wps) => reorderWaypoint(wps, id, direction));
  };
  const onSave = () => {
    downloadWaypoints(waypoints);
  };
  const onLoad = async (file: File) => {
    try {
      setWaypoints(await readWaypointsFile(file));
    } catch (err) {
      console.error("Failed to load waypoints:", err);
    }
  };
  const onClear = () => {
    setWaypoints((wps) => clearWaypoints(wps));
  };

  return {
    waypoints,
    pendingWaypoints,
    onAdd,
    onRemove,
    onRotate,
    onMove,
    onReorder,
    onSave,
    onLoad,
    onClear,
  };
}
