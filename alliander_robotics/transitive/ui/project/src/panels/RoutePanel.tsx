// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

import BackspaceIcon from "@mui/icons-material/Backspace";
import CloseIcon from "@mui/icons-material/Close";
import DeleteIcon from "@mui/icons-material/Delete";
import NorthIcon from "@mui/icons-material/North";
import SaveIcon from "@mui/icons-material/Save";
import SouthIcon from "@mui/icons-material/South";
import UploadFileIcon from "@mui/icons-material/UploadFile";
import Button from "@mui/material/Button";
import Card from "@mui/material/Card";
import IconButton from "@mui/material/IconButton";
import Stack from "@mui/material/Stack";
import TableBody from "@mui/material/TableBody";
import TableCell from "@mui/material/TableCell";
import TableRow from "@mui/material/TableRow";
import Tooltip from "@mui/material/Tooltip";
import ButtonGroup from "react-bootstrap/esm/ButtonGroup";
import Table from "react-bootstrap/esm/Table";
import type { Status } from "../status";
import { downloadWaypoints } from "../waypoint/waypointIO";
import { useWaypointPanel } from "./useWaypointPanel";
import "./panels.css";

export function RoutePanel({ status }: Readonly<{ status: Status }>) {
  const wpm = status.waypointManager;
  const waypoints = wpm.getWaypoints("route");
  const {
    fileInputRef,
    handleFileChange,
    handlePanelClick,
    isSelected,
    undoLastWaypoint,
  } = useWaypointPanel(status, "route");

  return (
    <Card
      className={isSelected ? "panelRow selected" : "panelRow"}
      onClick={handlePanelClick}
    >
      <div>
        <div className="sectionTitle">Route</div>
        <Stack direction="row" spacing={1}>
          <Tooltip title="Undo last point">
            <span>
              <Button
                variant="contained"
                onClick={undoLastWaypoint}
                disabled={waypoints.length < 1}
              >
                <BackspaceIcon />
              </Button>
            </span>
          </Tooltip>
          <Tooltip title="Clear all waypoints from map">
            <span>
              <Button
                variant="contained"
                type="button"
                aria-label="Clear all waypoints"
                onClick={() => {
                  if (
                    window.confirm(`Clear all ${waypoints.length} waypoints?`)
                  ) {
                    wpm.removeWaypoints("route");
                  }
                }}
                disabled={waypoints.length === 0}
              >
                <DeleteIcon />
              </Button>
            </span>
          </Tooltip>
          <Tooltip title="Save waypoints to file">
            <span>
              <Button
                variant="contained"
                type="button"
                aria-label="Save waypoints to file"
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
                aria-label="Load waypoints from file"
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
      </div>
      <Table>
        <TableBody sx={{ "& .MuiTableCell-root": { padding: "0px 2px" } }}>
          {waypoints.map((w, i) => (
            <TableRow key={w.id}>
              <TableCell component="th" scope="row">
                {i + 1}
              </TableCell>
              <TableCell>{w.lat?.toFixed(2)}</TableCell>
              <TableCell>{w.lng?.toFixed(2)}</TableCell>
              <TableCell>{w.rot_str()}</TableCell>
              <TableCell>
                <ButtonGroup>
                  <IconButton
                    type="button"
                    onClick={() => wpm.reorderWaypoint(w, "up")}
                    disabled={i === 0}
                  >
                    <NorthIcon />
                  </IconButton>
                  <IconButton
                    type="button"
                    onClick={() => wpm.reorderWaypoint(w, "down")}
                    disabled={i === waypoints.length - 1}
                  >
                    <SouthIcon />
                  </IconButton>
                  <IconButton
                    type="button"
                    onClick={() => wpm.removeWaypoint(w)}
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
