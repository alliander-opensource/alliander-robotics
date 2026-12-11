// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import Button from "@mui/material/Button";
import Card from "@mui/material/Card";
import Stack from "@mui/material/Stack";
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

  const sendZone = () =>
    callService<{ success: boolean; message: string; zone_ids: number[] }>(
      ros.services.manage_keepout_zones,
      {
        operation: 0,
        paths: [
          {
            header: { frame_id: "map" },
            poses: [
              {
                header: { frame_id: "map" },
                pose: {
                  position: {
                    latitude: 51.97740,
                    longitude: 5.95410,
                    altitude: 0,
                  },
                  orientation: { x: 0, y: 0, z: 0, w: 1 },
                },
              },
              {
                header: { frame_id: "map" },
                pose: {
                  position: {
                    latitude: 51.97740,
                    longitude: 5.95420,
                    altitude: 0,
                  },
                  orientation: { x: 0, y: 0, z: 0, w: 1 },
                },
              },
              {
                header: { frame_id: "map" },
                pose: {
                  position: {
                    latitude: 51.97730,
                    longitude: 5.95425,
                    altitude: 0,
                  },
                  orientation: { x: 0, y: 0, z: 0, w: 1 },
                },
              },
              {
                header: { frame_id: "map" },
                pose: {
                  position: {
                    latitude: 51.97725,
                    longitude: 5.95415,
                    altitude: 0,
                  },
                  orientation: { x: 0, y: 0, z: 0, w: 1 },
                },
              },
              {
                header: { frame_id: "map" },
                pose: {
                  position: {
                    latitude: 51.97730,
                    longitude: 5.95405,
                    altitude: 0,
                  },
                  orientation: { x: 0, y: 0, z: 0, w: 1 },
                },
              },
            ],
          },
        ],
        zone_id: 0,
      }
    )
    .then((response) => console.debug("Keepout zone response", response))
    .catch((error) => console.warn("Failed to send keepout zone: ", error));

  const handle_click = () => {
    status.setPanel("keepout");
  };

  const classes = ["panelRow"];
  if (status.panel === "keepout") {
    classes.push("selected");
  }

  return (
    <Card className={classes.join(" ")} onClick={handle_click}>
      <div className="sectionTitle">Keepout Zones</div>
      <Stack direction="row" spacing={1}>
        <Button
            variant="contained"
            onClick={sendZone}
          >
            Send zone
          </Button>
      </Stack>
    </Card>
  );
}
