// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import { type ChangeEvent, useRef } from "react";
import type { Status } from "../status";

type WaypointPanelGroup = Extract<
  Status["panel"],
  "route" | "keepout" | "dock"
>;

export function useWaypointPanel(
  status: Status,
  group: WaypointPanelGroup,
  onUndo?: () => void,
) {
  const fileInputRef = useRef<HTMLInputElement>(null);

  const handleFileChange = async (e: ChangeEvent<HTMLInputElement>) => {
    const file = e.target.files?.[0];
    try {
      if (file) {
        await status.waypointManager.loadWaypointsFromFile(group, file);
      }
    } finally {
      e.target.value = "";
    }
  };

  const handlePanelClick = () => {
    status.setPanel(group);
  };

  const undoLastWaypoint = () => {
    const waypoints = status.waypointManager.getWaypoints(group);
    const lastWaypoint = waypoints.at(-1);

    if (lastWaypoint) {
      status.waypointManager.removeWaypoint(lastWaypoint);
      onUndo?.();
    }
  };

  return {
    fileInputRef,
    handleFileChange,
    handlePanelClick,
    isSelected: status.panel === group,
    undoLastWaypoint,
  };
}
