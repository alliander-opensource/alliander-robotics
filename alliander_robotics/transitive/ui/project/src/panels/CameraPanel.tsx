// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import type { TeleoperationSettings } from "../capabilities/Teleoperation";
import { Teleoperation } from "../capabilities/Teleoperation";
import type { Camera, Robot } from "../missionHelpers";
import "./panels.css";

export const CameraPanel = ({
  robot,
  camera,
}: {
  robot: Robot;
  camera: Camera;
}) => {
  const settings: TeleoperationSettings = {
    camera_only: true,
    bitrate: 65,
    framerate: 2,
  };
  const teleoperation = (
    <Teleoperation robot={robot} camera={camera} settings={settings} />
  );

  return <div className="panelRow">{teleoperation}</div>;
};
