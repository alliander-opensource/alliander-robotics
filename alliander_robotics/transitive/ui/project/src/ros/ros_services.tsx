// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

export interface Service {
  name: string;
  type: string;
}

export interface Services {
  estop_trigger: Service;
  estop_reset: Service;
  nav2_stop: Service;
  trigger_charging: Service;
  manage_keepout_zones: Service;
}

export function Services(namespace: string) {
  const services: Services = {
    estop_trigger: {
      name: `/${namespace}/hardware/e_stop_trigger`,
      type: "std_srvs/srv/Trigger",
    },
    estop_reset: {
      name: `/${namespace}/hardware/e_stop_reset`,
      type: "std_srvs/srv/Trigger",
    },
    nav2_stop: {
      name: `/${namespace}/navigation/stop`,
      type: "std_srvs/srv/Trigger",
    },
    trigger_charging: {
      name: `/${namespace}/navigation/trigger_charging`,
      type: "std_srvs/srv/Trigger",
    },
    manage_keepout_zones: {
      name: "/manage_nogozones",
      type: "alliander_interfaces/srv/ManageKeepoutZones",
    },
  };

  return { services };
}
