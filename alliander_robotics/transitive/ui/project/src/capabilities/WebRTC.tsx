// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import { TransitiveCapability } from "@transitive-sdk/utils-web";
import { useCallback, useEffect, useState } from "react";
import type { Camera, Robot } from "../missionHelpers";
import "./capability.css";
import { generateJWT } from "./jwt";

export function WebRTC({
  robot,
  camera,
}: Readonly<{ robot: Robot; camera: Camera }>) {
  const [capability, setCapability] = useState(<div></div>);

  // Load the WebRTC capability with the given JWT token.
  const load_capability = useCallback(
    (token: string) => {
      if (camera === "none") {
        setCapability(<div className="capability">No camera selected</div>);
        return;
      }
      const embed = (
        <div className="camera_only">
          <TransitiveCapability
            key={`${robot}`}
            jwt={token}
            ssl="true"
            count="1"
            disabledeviceverification="true"
            type="rostopic"
            rosversion="2"
            source={`/${camera}/color/image`}
            hardware="nvidia"
          />
        </div>
      );
      setCapability(<div className="capability">{embed}</div>);
    },
    [robot, camera],
  );

  // Generate JWT token on mount
  useEffect(() => {
    generateJWT(robot, "@transitive-robotics/remote-teleop").then(
      ({ jwtToken: token }) => {
        load_capability(token);
      },
      (error) => {
        setCapability(<div className="capability">Error: {error}</div>);
      },
    );
  }, [robot, load_capability]);

  // Render the widget.
  return <div className="widget">{capability}</div>;
}
