// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

import { useState } from "react";
import { headingFromQuaternion } from "../missionHelpers";
import type { StatusInterface } from "../status";

export interface Subscription {
  topic: string;
  fields: string[];
  callback: (data: any) => void;
}

export interface Subscriptions {
  time: number | null;
  battery: number | null;
  estop: boolean | null;
  reachedCount: number;
  plan: [number, number][] | null;
}

export function Subscriptions(status: StatusInterface) {
  const [time, setTime] = useState<number | null>(null);
  const [battery, setBattery] = useState<number | null>(null);
  const [estop, setEstop] = useState<boolean | null>(null);
  const [reachedCount, setReachedCount] = useState<number>(0);
  const [plan, setPlan] = useState<[number, number][] | null>(null);

  const wpm = status.waypointManager;

  const subscription_list: Subscription[] = [
    {
      topic: "/clock",
      fields: ["/clock/sec"],
      callback: (data: any) => {
        if (data && data.length >= 1) {
          setTime(data[0]);
        }
      },
    },
    {
      topic: `/${status.namespace}/battery/battery_status`,
      fields: ["/percentage"],
      callback: (data: any) => {
        if (data && data.length >= 1) {
          setBattery(data[0]);
        }
      },
    },
    {
      topic: `/${status.namespace}/hardware/e_stop`,
      fields: ["/data"],
      callback: (data: any) => {
        console.log("E-Stop data received:", data);
        if (data && data.length >= 1) {
          setEstop(data[0]);
        }
      },
    },
    {
      topic: `/${status.namespace}/odometry/global`,
      fields: ["/pose/pose/orientation"],
      callback: (data: any) => {
        const wp = wpm.getWaypoint("robot", 0);
        if (!wp) return;
        wp.rot = headingFromQuaternion(data[0]);
        wpm.updateWaypoint(wp);
      },
    },
    {
      topic: "/ublox/gps/fix",
      fields: ["/latitude", "/longitude"],
      callback: (data: any) => {
        if (data && data.length >= 2) {
          const wp = wpm.getWaypoint("robot", 0);
          if (!wp) return;
          wp.lat = data[0];
          wp.lng = data[1];
          wpm.updateWaypoint(wp);
        }
      },
    },
    {
      topic: `/${status.namespace}/nav2_manager/reached_count`,
      fields: ["/data"],
      callback: (data: any) => {
        if (data && data.length >= 1) {
          setReachedCount(data[0]);
        }
      },
    },
    {
      topic: `/${status.namespace}/plan_gps`,
      fields: ["/poses"],
      callback: (data: any) => {
        const plan: [number, number][] = [];
        if (data && data.length >= 1) {
          const GeoPath = data[0];
          for (const GeoPoseStamped of GeoPath) {
            const GeoPose = GeoPoseStamped.pose;
            const GeoPoint = GeoPose.position;
            plan.push([GeoPoint.latitude, GeoPoint.longitude]);
          }
        }
        setPlan(plan);
      },
    },
  ];

  const subscriptions: Subscriptions = {
    time,
    battery,
    estop,
    reachedCount,
    plan,
  };

  return { subscriptions, subscription_list };
}
