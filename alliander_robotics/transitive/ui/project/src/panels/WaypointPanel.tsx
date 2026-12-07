// SPDX-FileCopyrightText: Alliander N. V.
//
// SPDX-License-Identifier: Apache-2.0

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
import type { ChangeEvent } from "react";
import { useRef } from "react";
import ButtonGroup from "react-bootstrap/esm/ButtonGroup";
import Table from "react-bootstrap/esm/Table";
import type { StatusInterface } from "../status";
import type { UseWaypoints } from "../waypoint/useWaypoints";
import "./panels.css";

export function WaypointPanel({
  status,
  wp,
}: Readonly<{ status: StatusInterface; wp: UseWaypoints }>) {
  const fileInputRef = useRef<HTMLInputElement>(null);
  const isEmpty = wp.waypoints.length === 0;

  const handleFileChange = (e: ChangeEvent<HTMLInputElement>) => {
    const file = e.target.files?.[0];
    if (file) {
      wp.onLoad(file);
    }
    e.target.value = "";
  };

  const handle_click = () => {
    status.setPanel("waypoints");
  };

  const classes = ["panelRow"];
  if (status.panel === "waypoints") {
    classes.push("selected");
  }

  return (
    <Card className={classes.join(" ")} onClick={handle_click}>
      <div>
        <div className="sectionTitle">Waypoints</div>
        <Stack direction="row" spacing={1}>
          <Button
            variant="contained"
            type="button"
            onClick={wp.onSave}
            disabled={isEmpty}
          >
            <SaveIcon />
          </Button>
          <Button
            variant="contained"
            type="button"
            onClick={() => fileInputRef.current?.click()}
          >
            <UploadFileIcon />
          </Button>
          <input
            ref={fileInputRef}
            type="file"
            accept="application/json,.json"
            onChange={handleFileChange}
            hidden
          />
          <Button
            variant="contained"
            type="button"
            onClick={() => {
              if (
                window.confirm(`Clear all ${wp.waypoints.length} waypoints?`)
              ) {
                wp.onClear();
              }
            }}
            disabled={isEmpty}
          >
            <DeleteIcon />
          </Button>
        </Stack>
      </div>
      <Table>
        <TableBody sx={{ "& .MuiTableCell-root": { padding: "0px 2px" } }}>
          {wp.waypoints.map((w, i) => (
            <TableRow key={w.id}>
              <TableCell component="th" scope="row">
                {i + 1}
              </TableCell>
              <TableCell>{w.lat.toFixed(2)}</TableCell>
              <TableCell>{w.lng.toFixed(2)}</TableCell>
              <TableCell>{w.rot_str()}</TableCell>
              <TableCell>
                <ButtonGroup>
                  <IconButton
                    type="button"
                    onClick={() => wp.onReorder(w.id, "up")}
                    disabled={i === 0}
                  >
                    <NorthIcon />
                  </IconButton>
                  <IconButton
                    type="button"
                    onClick={() => wp.onReorder(w.id, "down")}
                    disabled={i === wp.waypoints.length - 1}
                  >
                    <SouthIcon />
                  </IconButton>
                  <IconButton type="button" onClick={() => wp.onRemove(w.id)}>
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
