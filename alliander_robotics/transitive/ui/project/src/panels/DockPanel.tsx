// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import CloseIcon from "@mui/icons-material/Close";
import SendIcon from "@mui/icons-material/Send";

import Card from "@mui/material/Card";
import IconButton from "@mui/material/IconButton";
import TableBody from "@mui/material/TableBody";
import TableCell from "@mui/material/TableCell";
import TableRow from "@mui/material/TableRow";
import ButtonGroup from "react-bootstrap/esm/ButtonGroup";
import Table from "react-bootstrap/esm/Table";
import { useRos } from "../capabilities/RosTool";
import { type GeoPoseStamped, QuaternionFromHeading } from "../missionHelpers";
import type { Ros } from "../ros/ros";
import type { Status } from "../status";
import type { Waypoint } from "../waypoint/Waypoint";
import "./panels.css";
import { useWaypointPanel } from "./useWaypointPanel";

export function DockPanel({
  ros,
  status,
}: Readonly<{ ros: Ros; status: Status }>) {
  const wpm = status.waypointManager;
  const { publish } = useRos();

  const wp = wpm.getWaypoint("dock", 0);
  const { handlePanelClick, isSelected } = useWaypointPanel(status, "dock");

  function publish_geopose_dock(wp: Waypoint) {
    if (!wp.lat || !wp.lng) return;
    const geopose: GeoPoseStamped = {
      header: { frame_id: "map" },
      pose: {
        position: { latitude: wp.lat, longitude: wp.lng, altitude: 0 },
        orientation: QuaternionFromHeading(wp.rot),
      },
    };
    publish(ros.publishers.geopose_dock, geopose);
    console.log("Published geopose_dock:", geopose);
  }

  return (
    <Card
      className={isSelected ? "panelRow selected" : "panelRow"}
      onClick={handlePanelClick}
    >
      <div className="sectionTitle">Dock</div>
      {wp ? (
        <Table>
          <TableBody sx={{ "& .MuiTableCell-root": { padding: "0px 2px" } }}>
            <TableRow>
              <TableCell>{"🏠"}</TableCell>
              <TableCell>{wp.lat?.toFixed(2)}</TableCell>
              <TableCell>{wp.lng?.toFixed(2)}</TableCell>
              <TableCell>{wp.rot_str()}</TableCell>
              <TableCell>
                <ButtonGroup>
                  <IconButton
                    type="button"
                    onClick={() => publish_geopose_dock(wp)}
                  >
                    <SendIcon />
                  </IconButton>
                  <IconButton
                    type="button"
                    onClick={() => wpm.removeWaypoint(wp)}
                  >
                    <CloseIcon />
                  </IconButton>
                </ButtonGroup>
              </TableCell>
            </TableRow>
          </TableBody>
        </Table>
      ) : null}
    </Card>
  );
}
