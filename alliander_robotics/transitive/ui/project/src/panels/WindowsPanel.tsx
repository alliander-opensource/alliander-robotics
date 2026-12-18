// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import Card from "@mui/material/Card";
import { HealthMonitor } from "../capabilities/HealthMonitor";
import { RosTool } from "../capabilities/RosTool";
import type { TeleoperationSettings } from "../capabilities/Teleoperation";
import { Teleoperation } from "../capabilities/Teleoperation";
import type { Ros } from "../ros/ros";
import { FloatingPanel } from "./floating_panel/FloatingPanel";
import type { Camera, Robot } from "./missionHelpers";
import "./panels.css";

export function WindowsPanel({
  robot,
  camera,
  ros,
}: Readonly<{ robot: Robot; camera: Camera; ros: Ros }>) {
  const rosTool = <RosTool />;
  const settings: TeleoperationSettings = {
    camera_only: false,
    bitrate: 100,
    framerate: 15,
  };
  const teleoperation = (
    <Teleoperation robot={robot} camera={camera} settings={settings} />
  );
  const healthMonitor = <HealthMonitor robot={robot} ros={ros} />;

  return (
    <Card className="panelRow">
      <div className="sectionTitle">Windows</div>
      <FloatingPanel
        label="Teleoperation"
        robot={robot}
        content={teleoperation}
      />
      <FloatingPanel
        label="Health Monitor"
        robot={robot}
        content={healthMonitor}
      />
      <FloatingPanel label="ROS Tool" robot={robot} content={rosTool} />
    </Card>
  );
}
