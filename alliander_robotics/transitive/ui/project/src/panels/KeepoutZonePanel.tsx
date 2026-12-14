// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import CloseIcon from "@mui/icons-material/Close";
import DeleteIcon from "@mui/icons-material/Delete";
import DeleteForeverIcon from '@mui/icons-material/DeleteForever';
import SendIcon from "@mui/icons-material/Send";
import Button from "@mui/material/Button";
import Card from "@mui/material/Card";
import IconButton from "@mui/material/IconButton";
import Stack from "@mui/material/Stack";
import TableBody from "@mui/material/TableBody";
import TableCell from "@mui/material/TableCell";
import TableRow from "@mui/material/TableRow";
import { useState } from "react";
import ButtonGroup from "react-bootstrap/esm/ButtonGroup";
import Table from "react-bootstrap/esm/Table";
import { useRos } from "../capabilities/RosTool";
import type { Ros } from "../ros/ros";
import type { Status } from "../status";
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
      setMessage(error instanceof Error ? error.message : "Failed to remove keepout zones.");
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
      setMessage(error instanceof Error ? error.message : "Failed to send keepout zone.");
    } finally {
      setIsSubmitting(false);
    }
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
        <Stack direction="row" spacing={1}>
          <Button
            variant="contained"
            onClick={sendZone}
            disabled={waypoints.length < 3 || isSubmitting}
          >
            <SendIcon />
          </Button>
          <Button
            variant="contained"
            onClick={() => {
              if (window.confirm(`Clear all ${waypoints.length} keepout points?`)) {
                wpm.removeWaypoints("keepout");
                setMessage(null);
              }
            }}
            disabled={waypoints.length === 0}
          >
            <DeleteIcon />
          </Button>
          <Button
            variant="contained"
            onClick={removeZones}
            disabled={isSubmitting}
          >
            <DeleteForeverIcon />
          </Button>
        </Stack>
        {message ? <div className="keepoutMessage">{message}</div> : null}
      </div>
      <Table>
        <TableBody sx={{ "& .MuiTableCell-root": { padding: "0px 2px" } }}>
          {waypoints.map((waypoint, index) => (
            <TableRow key={waypoint.id}>
              <TableCell component="th" scope="row">
                {index + 1}
              </TableCell>
              <TableCell>{waypoint.lat?.toFixed(2)}</TableCell>
              <TableCell>{waypoint.lng?.toFixed(2)}</TableCell>
              <TableCell>
                <ButtonGroup>
                  <IconButton
                    type="button"
                    onClick={() => wpm.removeWaypoint(waypoint)}
                  >
                    <CloseIcon />
                  </IconButton>
                </ButtonGroup>
              </TableCell>
            </TableRow>
          ))}
        </TableBody>
      </Table>
    </Card>
  );
}
