// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import { useEffect, useRef, useState } from "react";
import "./App.css";
import { RosProvider } from "./capabilities/RosTool";
import { MapComponent } from "./map/Map";
import type { Camera, Device } from "./missionHelpers";
import { CameraPanel } from "./panels/CameraPanel";
import { ControlPanel } from "./panels/ControlPanel";
import { DevicePanel } from "./panels/DevicePanel";
import { DockPanel } from "./panels/DockPanel";
import { KeepoutZonePanel } from "./panels/KeepoutZonePanel";
import { MissionPanel } from "./panels/MissionPanel";
import { RoutePanel } from "./panels/RoutePanel";
import { StatusPanel } from "./panels/StatusPanel";
import { WindowsPanel } from "./panels/WindowsPanel";
import { createRos } from "./ros/ros";
import { Status } from "./status";
import { Waypoint } from "./waypoint/Waypoint";

const DEFAULT_DEVICE: Device = "simulation";
const DEFAULT_CAMERA: Camera = "none";

function App() {
  const [device, setDevice] = useState<Device>(DEFAULT_DEVICE);
  const [camera, setCamera] = useState<Camera>(DEFAULT_CAMERA);
  const status = Status();
  status.namespace = device === "lynx" ? "lynx" : "panther";

  // Initialize the robot waypoint:
  const wpm_ref = useRef(status.waypointManager);
  useEffect(() => {
    wpm_ref.current.addWaypoint(new Waypoint("robot"));
  }, []);

  // Start ROS:
  const ros = createRos(status);

  // UI Components:
  const map = <MapComponent status={status} ros={ros} />;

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
  const statusPanel = <StatusPanel ros={ros} status={status} />;
  const controlPanel = <ControlPanel ros={ros} />;
  const missionPanel = <MissionPanel ros={ros} status={status} />;
  const waypointPanel = <RoutePanel status={status} />;
  const keepoutZonePanel = <KeepoutZonePanel ros={ros} status={status} />;
  const dockPanel = <DockPanel status={status} />;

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
      {keepoutZonePanel}
      {dockPanel}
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
