// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import Card from "@mui/material/Card";
import FormControl from "@mui/material/FormControl";
import FormControlLabel from "@mui/material/FormControlLabel";
import Radio from "@mui/material/Radio";
import RadioGroup from "@mui/material/RadioGroup";
import { useEffect } from "react";
import type { Camera, Robot } from "../missionHelpers";

export const DevicePanel = ({
  robot,
  setRobot,
  camera,
  setCamera,
}: {
  robot: Robot;
  setRobot: (robot: Robot) => void;
  camera: Camera;
  setCamera: (camera: Camera) => void;
}) => {
  const ROBOTS: Robot[] = ["simulation", "panther", "lynx"];
  const ROBOTS_STORAGE_KEY = "robot";
  const CAMERAS: Camera[] = ["zed", "realsense", "none"];
  const CAMERA_STORAGE_KEY = "camera";

  useEffect(() => {
    setRobot(sessionStorage.getItem(ROBOTS_STORAGE_KEY) as Robot);
  }, [setRobot]);

  useEffect(() => {
    setCamera(sessionStorage.getItem(CAMERA_STORAGE_KEY) as Camera);
  }, [setCamera]);

  const handleRobotChange = (value: Robot) => {
    setRobot(value);
    sessionStorage.setItem(ROBOTS_STORAGE_KEY, value);
    window.location.reload();
  };

  const handleCameraChange = (value: Camera) => {
    setCamera(value);
    sessionStorage.setItem(CAMERA_STORAGE_KEY, value);
  };

  return (
    <Card className="panelRow">
      <div className="sectionTitle">Device</div>
      <FormControl>
        <RadioGroup
          row
          value={robot}
          onChange={(e) => handleRobotChange(e.target.value as Robot)}
        >
          {ROBOTS.map((name) => (
            <FormControlLabel
              key={name}
              value={name}
              control={<Radio />}
              label={name.charAt(0).toUpperCase() + name.slice(1)}
            />
          ))}
        </RadioGroup>
        <RadioGroup
          row
          value={camera}
          onChange={(e) => handleCameraChange(e.target.value as Camera)}
        >
          {CAMERAS.map((name) => (
            <FormControlLabel
              key={name}
              value={name}
              control={<Radio />}
              label={name.charAt(0).toUpperCase() + name.slice(1)}
            />
          ))}
        </RadioGroup>
      </FormControl>
    </Card>
  );
};
