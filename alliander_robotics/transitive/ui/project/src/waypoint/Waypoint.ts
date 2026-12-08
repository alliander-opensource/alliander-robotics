// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

let nextId = 0;

export class Waypoint {
  readonly id: number;
  lat: number;
  lng: number;
  rot: number | null;
  group: string | null;
  index: number | null = null;

  reached: boolean = false;
  current: boolean = false;

  constructor(
    lat: number,
    lng: number,
    rot: number | null = null,
    group: string | null = null,
  ) {
    this.id = nextId++;
    this.lat = lat;
    this.lng = lng;
    this.rot = rot;
    this.group = group;
  }

  setReached(reached: boolean) {
    this.reached = reached;
  }

  setCurrent(current: boolean) {
    this.current = current;
  }

  setRotation(rot: number) {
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
