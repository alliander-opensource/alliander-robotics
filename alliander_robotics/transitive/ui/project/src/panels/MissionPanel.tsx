// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

import PauseIcon from "@mui/icons-material/Pause";
import PlayArrowIcon from "@mui/icons-material/PlayArrow";
import PlayCircleFilledIcon from "@mui/icons-material/PlayCircleFilled";
import StopIcon from "@mui/icons-material/Stop";
import Button from "@mui/material/Button";
import Card from "@mui/material/Card";
import Stack from "@mui/material/Stack";
import { useRos } from "../capabilities/RosTool";
import type { TriggerResponse } from "../missionHelpers";
import { toGeoPath } from "../missionHelpers";
import type { Ros } from "../ros/ros";
import type { StatusInterface } from "../status";
import type { Waypoint } from "../waypoint/Waypoint";
import "./panels.css";

export function MissionPanel({
  ros,
  status,
}: Readonly<{
  ros: Ros;
  status: StatusInterface;
}>) {
  const wpm = status.waypointManager;
  const waypoints = wpm.getWaypoints("route");
  const { ready, publish, callService } = useRos();

  const sendRoute = (route: Waypoint[]) => {
    publish(ros.publishers.geopath, toGeoPath(route));
  };

  const stopNav2 = () => {
    callService<TriggerResponse>(ros.services.nav2_stop, {})
      .then((response) => console.debug("nav2 stop response", response))
      .catch((error) => console.warn("Failed to stop nav2", error));
  };

  const onStart = () => {
    sendRoute(wpm.getPendingWaypoints("route"));
    status.setMission("running");
  };

  const onStop = () => {
    stopNav2();
    status.setMission("idle");
  };

  const onPauseResume = () => {
    if (status.mission === "running") {
      stopNav2();
      status.setMission("paused");
    } else {
      sendRoute(wpm.getPendingWaypoints("route"));
      status.setMission("running");
    }
  };

  return (
    <Card className="panelRow">
      <div className="sectionTitle">Mission</div>
      <Stack direction="row" spacing={1}>
        <Button
          variant="contained"
          onClick={onStart}
          disabled={
            !ready || status.mission !== "idle" || waypoints.length === 0
          }
        >
          <PlayCircleFilledIcon />
        </Button>
        <Button
          variant="contained"
          onClick={onPauseResume}
          disabled={!ready || status.mission === "idle"}
        >
          {status.mission === "paused" ? <PlayArrowIcon /> : <PauseIcon />}
        </Button>
        <Button
          variant="contained"
          onClick={onStop}
          disabled={!ready || status.mission === "idle"}
        >
          <StopIcon />
        </Button>
      </Stack>
    </Card>
  );
}
