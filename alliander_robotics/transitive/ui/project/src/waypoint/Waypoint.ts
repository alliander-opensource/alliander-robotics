// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

let nextId = 0;

const waypointGroup = {
  robot: "robot",
  route: "route",
  keepout: "keepout",
  dock: "dock",
} as const;
export type waypointGroup = (typeof waypointGroup)[keyof typeof waypointGroup];

export class Waypoint {
  readonly id: number;
  group: waypointGroup;
  lat: number | null;
  lng: number | null;
  rot: number | null;

  constructor(
    group: waypointGroup,
    lat: number | null = null,
    lng: number | null = null,
    rot: number | null = null,
  ) {
    this.id = nextId++;
    this.group = group;
    this.lat = lat;
    this.lng = lng;
    this.rot = rot;
  }

  rot_deg(): number | null {
    return this.rot !== null ? (this.rot * (180 / Math.PI) + 360) % 360 : null;
  }
  rot_str(): string {
    const deg = this.rot_deg();
    return deg !== null ? `${String(Math.floor(deg)).padStart(3, "0")}°` : "";
  }
}
