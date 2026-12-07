// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0
import { useState } from "react";

const missionStates = ["idle", "running", "paused"] as const;
const panelStates = ["waypoints", "dock"] as const;

export interface StatusInterface {
  mission: (typeof missionStates)[number];
  setMission: (value: (typeof missionStates)[number]) => void;
  panel: (typeof panelStates)[number];
  setPanel: (value: (typeof panelStates)[number]) => void;
  dock: [number, number] | null;
  setDock: (value: [number, number] | null) => void;
}

export function Status(): StatusInterface {
  const [mission, setMission] =
    useState<(typeof missionStates)[number]>("idle");
  const [panel, setPanel] = useState<(typeof panelStates)[number]>("waypoints");
  const [dock, setDock] = useState<[number, number] | null>(null);

  const status: StatusInterface = {
    mission,
    setMission,
    panel,
    setPanel,
    dock,
    setDock,
  };
  return status;
}
