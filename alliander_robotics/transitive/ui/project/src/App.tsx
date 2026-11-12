// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import { useState } from "react";
import "./App.css";
import { RosProvider } from "./capabilities/RosTool";
import { MapComponent } from "./map/Map";
import type { Camera, Device } from "./missionHelpers";
import { CameraPanel } from "./panels/CameraPanel";
import { ControlPanel } from "./panels/ControlPanel";
import { DevicePanel } from "./panels/DevicePanel";
import { MissionPanel } from "./panels/MissionPanel";
import { StatusPanel } from "./panels/StatusPanel";
import { WaypointPanel } from "./panels/WaypointPanel";
import { WindowsPanel } from "./panels/WindowsPanel";
import { createRos } from "./ros/ros";
import { Status } from "./status";
import { useWaypoints } from "./waypoint/useWaypoints";

const DEFAULT_DEVICE: Device = "simulation";
const DEFAULT_CAMERA: Camera = "none";

function App() {
  const [device, setDevice] = useState<Device>(DEFAULT_DEVICE);
  const [camera, setCamera] = useState<Camera>(DEFAULT_CAMERA);
  const [status] = useState<Status>(() => new Status());
  const namespace = device === "lynx" ? "lynx" : "panther";
  const ros = createRos(namespace);
  const wp = useWaypoints(ros, status);

  // UI Components:
  const map = <MapComponent ros={ros} wp={wp} />;

  // Panels:
  const cameraPanel = <CameraPanel device={device} camera={camera} />;
  const devicePanel = (
    <DevicePanel
      device={device}
      setDevice={setDevice}
      camera={camera}
      setCamera={setCamera}
    />
  );
  const windowsPanel = (
    <WindowsPanel device={device} camera={camera} ros={ros} />
  );
  const statusPanel = <StatusPanel ros={ros} />;
  const controlPanel = <ControlPanel ros={ros} />;
  const missionPanel = <MissionPanel ros={ros} wp={wp} status={status} />;
  const waypointPanel = <WaypointPanel wp={wp} />;

  // Sections:
  const mapSection = <div className="mapSection">{map}</div>;
  const rightSection = (
    <div className="rightSection">
      {cameraPanel}
      {devicePanel}
      {windowsPanel}
      {statusPanel}
      {controlPanel}
      {missionPanel}
      {waypointPanel}
    </div>
  );

  return (
    <RosProvider device={device} ros={ros}>
      <div className="app">
        {mapSection}
        {rightSection}
      </div>
    </RosProvider>
  );
}

export default App;
