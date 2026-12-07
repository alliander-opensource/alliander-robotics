// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import Card from "@mui/material/Card";
import type { StatusInterface } from "../status";
import "./panels.css";

export function DockPanel({ status }: Readonly<{ status: StatusInterface }>) {
  const handle_click = () => {
    status.setPanel("dock");
  };

  const classes = ["panelRow"];
  if (status.panel === "dock") {
    classes.push("selected");
  }

  return (
    <Card className={classes.join(" ")} onClick={handle_click}>
      <div className="sectionTitle">Dock</div>
      {status.dock
        ? `Dock coordinates: [${status.dock[0].toFixed(4)}, ${status.dock[1].toFixed(4)}]`
        : "No dock set"}
    </Card>
  );
}
