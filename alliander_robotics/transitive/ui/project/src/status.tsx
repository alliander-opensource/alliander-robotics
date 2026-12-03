// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

export class Status {
  mission: "idle" | "running" | "paused" = "idle";

  setMission(mission: "idle" | "running" | "paused") {
    this.mission = mission;
  }
}
