// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0
import { useState } from "react";
import { WaypointManager } from "./waypoint/WaypointManager";

const missionStates = ["idle", "running", "paused"] as const;
const panelStates = ["route", "keepout", "dock"] as const;

export interface Status {
  namespace: string;
  mission: (typeof missionStates)[number];
  setMission: (value: (typeof missionStates)[number]) => void;
  panel: (typeof panelStates)[number];
  setPanel: (value: (typeof panelStates)[number]) => void;
  waypointManager: WaypointManager;
}

export function Status(): Status {
  const namespace = "undefined";
  const [mission, setMission] =
    useState<(typeof missionStates)[number]>("idle");
  const [panel, setPanel] = useState<(typeof panelStates)[number]>("route");

  const waypointManager = WaypointManager();

  const status: Status = {
    namespace,
    mission,
    setMission,
    panel,
    setPanel,
    waypointManager,
  };
  return status;
}
