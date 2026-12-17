// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import CloseIcon from "@mui/icons-material/Close";
import Card from "@mui/material/Card";
import IconButton from "@mui/material/IconButton";
import TableBody from "@mui/material/TableBody";
import TableCell from "@mui/material/TableCell";
import TableRow from "@mui/material/TableRow";
import ButtonGroup from "react-bootstrap/esm/ButtonGroup";
import Table from "react-bootstrap/esm/Table";
import type { Status } from "../status";
import { useWaypointPanel } from "./useWaypointPanel";
import "./panels.css";

export function DockPanel({ status }: Readonly<{ status: Status }>) {
  const wpm = status.waypointManager;
  const wp = wpm.getWaypoint("dock", 0);
  const { handlePanelClick, isSelected } = useWaypointPanel(status, "dock");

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
