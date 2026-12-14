// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import BackspaceIcon from "@mui/icons-material/Backspace";
import DeleteIcon from "@mui/icons-material/Delete";
import DeleteForeverIcon from "@mui/icons-material/DeleteForever";
import SaveIcon from "@mui/icons-material/Save";
import SendIcon from "@mui/icons-material/Send";
import UploadFileIcon from "@mui/icons-material/UploadFile";
import Button from "@mui/material/Button";
import Card from "@mui/material/Card";
import Stack from "@mui/material/Stack";
import Tooltip from "@mui/material/Tooltip";
import { type ChangeEvent, useRef, useState } from "react";
import { useRos } from "../capabilities/RosTool";
import type { Ros } from "../ros/ros";
import type { Status } from "../status";
import { downloadWaypoints } from "../waypoint/waypointIO";
import "./panels.css";

export function KeepoutZonePanel({
  ros,
  status,
}: Readonly<{
  ros: Ros;
  status: Status;
}>) {
  const { callService } = useRos();
  const wpm = status.waypointManager;
  const waypoints = wpm.getWaypoints("keepout");
  const [isSubmitting, setIsSubmitting] = useState(false);
  const [message, setMessage] = useState<string | null>(null);
  const fileInputRef = useRef<HTMLInputElement>(null);

  const removeZones = async () => {
    setIsSubmitting(true);
    setMessage(null);

    try {
      const response = await callService<{
        success: boolean;
        message: string;
        zone_ids: number[];
      }>(ros.services.manage_keepout_zones, {
        operation: 2,
      });

      setMessage(response.message);
    } catch (error) {
      console.warn("Failed to remove keepout zones: ", error);
      setMessage(
        error instanceof Error
          ? error.message
          : "Failed to remove keepout zones.",
      );
    } finally {
      setIsSubmitting(false);
    }
  };

  const sendZone = async () => {
    if (waypoints.length < 3) {
      setMessage("Add at least three keepout points.");
      return;
    }

    setIsSubmitting(true);
    setMessage(null);

    const poses = waypoints
      .filter((waypoint) => waypoint.lat !== null && waypoint.lng !== null)
      .map((waypoint) => ({
        header: { frame_id: "map" },
        pose: {
          position: {
            latitude: waypoint.lat,
            longitude: waypoint.lng,
            altitude: 0,
          },
          orientation: { x: 0, y: 0, z: 0, w: 1 },
        },
      }));

    try {
      const response = await callService<{
        success: boolean;
        message: string;
        zone_ids: number[];
      }>(ros.services.manage_keepout_zones, {
        operation: 0,
        paths: [
          {
            header: { frame_id: "map" },
            poses,
          },
        ],
        zone_id: 0,
      });

      setMessage(response.message);
    } catch (error) {
      console.warn("Failed to send keepout zone: ", error);
      setMessage(
        error instanceof Error ? error.message : "Failed to send keepout zone.",
      );
    } finally {
      setIsSubmitting(false);
    }
  };

  const undoLastWaypoint = () => {
    const lastWaypoint = waypoints.at(-1);

    if (lastWaypoint) {
      wpm.removeWaypoint(lastWaypoint);
      setMessage(null);
    }
  };

  const handleFileChange = async (e: ChangeEvent<HTMLInputElement>) => {
    const file = e.target.files?.[0];
    if (file) {
      await wpm.loadWaypointsFromFile("keepout", file);
    }
    e.target.value = "";
  };

  const handle_click = () => {
    status.setPanel("keepout");
  };

  const classes = ["panelRow"];
  if (status.panel === "keepout") {
    classes.push("selected");
  }

  return (
    <Card className={classes.join(" ")} onClick={handle_click}>
      <div>
        <div className="sectionTitle">Keepout Zones</div>
        <Stack spacing={1}>
          <Stack direction="row" spacing={1}>
            <Tooltip title="Send keepout zone">
              <span>
                <Button
                  variant="contained"
                  onClick={sendZone}
                  disabled={waypoints.length < 3 || isSubmitting}
                >
                  <SendIcon />
                </Button>
              </span>
            </Tooltip>
            <Tooltip title="Undo last point">
              <span>
                <Button
                  variant="contained"
                  onClick={undoLastWaypoint}
                  disabled={waypoints.length < 1 || isSubmitting}
                >
                  <BackspaceIcon />
                </Button>
              </span>
            </Tooltip>
            <Tooltip title="Clear all points">
              <span>
                <Button
                  variant="contained"
                  onClick={() => {
                    if (
                      window.confirm(
                        `Clear all ${waypoints.length} keepout points?`,
                      )
                    ) {
                      wpm.removeWaypoints("keepout");
                      setMessage(null);
                    }
                  }}
                  disabled={waypoints.length === 0}
                >
                  <DeleteIcon />
                </Button>
              </span>
            </Tooltip>
            <Tooltip title="Delete all keepout zones">
              <span>
                <Button
                  variant="contained"
                  onClick={() => {
                    if (window.confirm("Clear all keepout zones?")) {
                      void removeZones();
                      setMessage(null);
                    }
                  }}
                  disabled={isSubmitting}
                >
                  <DeleteForeverIcon />
                </Button>
              </span>
            </Tooltip>
          </Stack>
          <Stack direction="row" spacing={1}>
            <Tooltip title="Save waypoints to file">
              <span>
                <Button
                  variant="contained"
                  type="button"
                  onClick={() => downloadWaypoints(waypoints)}
                  disabled={waypoints.length === 0}
                >
                  <SaveIcon />
                </Button>
              </span>
            </Tooltip>
            <Tooltip title="Load waypoints from file">
              <span>
                <Button
                  variant="contained"
                  type="button"
                  onClick={() => fileInputRef.current?.click()}
                >
                  <UploadFileIcon />
                </Button>
              </span>
            </Tooltip>
            <input
              ref={fileInputRef}
              type="file"
              accept="application/json,.json"
              onChange={handleFileChange}
              hidden
            />
          </Stack>
        </Stack>
        {message ? <div className="keepoutMessage">{message}</div> : null}
      </div>
    </Card>
  );
}
