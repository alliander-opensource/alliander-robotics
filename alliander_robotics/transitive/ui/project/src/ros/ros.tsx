// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

import type { Status } from "../status";
import { Publishers } from "./ros_publishers";
import { Services } from "./ros_services";
import type { Subscription } from "./ros_subscriptions";
import { Subscriptions } from "./ros_subscriptions";

export interface Ros {
  subscription_list: Subscription[];
  subscriptions: Subscriptions;
  publishers: Publishers;
  services: Services;
}

export function createRos(status: Status) {
  const { subscriptions, subscription_list } = Subscriptions(status);
  const { publishers } = Publishers(status.namespace);
  const { services } = Services(status.namespace);

  return { subscriptions, subscription_list, publishers, services };
}
