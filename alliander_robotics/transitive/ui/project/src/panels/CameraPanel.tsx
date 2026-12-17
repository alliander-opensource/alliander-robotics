// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import { WebRTC } from "../capabilities/WebRTC";
import type { Camera, Robot } from "../missionHelpers";
import "./panels.css";

export const CameraPanel = ({
  robot,
  camera,
}: {
  robot: Robot;
  camera: Camera;
}) => {
  const webRTC = <WebRTC robot={robot} camera={camera} />;

  return <div className="panelRow">{webRTC}</div>;
};
