// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

import { TransitiveCapability } from "@transitive-sdk/utils-web";
import { useEffect, useRef, useState } from "react";
import type { Robot } from "../missionHelpers";
import type { Ros } from "../ros/ros";
import "./capability.css";
import "./HealthMonitor.css";
import { generateJWT } from "./jwt";

export function HealthMonitor({
  robot,
  ros,
}: Readonly<{ robot: Robot; ros: Ros }>) {
  const [jwtToken, setJwtToken] = useState("");
  const [jwtError, setJwtError] = useState<string | null>(null);
  const [capability, setCapability] = useState(
    <div className="health-capability"></div>,
  );

  const robot_ref = useRef(robot);

  // Generate JWT token on mount
  useEffect(() => {
    generateJWT(robot, "@transitive-robotics/health-monitoring").then(
      ({ jwtToken: token, jwtError: error }) => {
        setJwtToken(token);
        setJwtError(error);
      },
    );
  }, [robot]);

  // Update the capability when the JWT token changes
  useEffect(() => {
    if (!jwtToken) {
      return;
    }

    const embed = (
      <TransitiveCapability
        key={`${robot_ref.current}`}
        jwt={jwtToken}
        ssl="true"
      />
    );

    setCapability(<div className="capability">{embed}</div>);
  }, [jwtToken]);

  // Create a widget
  const widget = <>{capability}</>;

  // Render the widget.
  return (
    <div className="widget">
      Time: {ros.subscriptions.time}
      {jwtError ? <p>Error: {jwtError}</p> : widget}
    </div>
  );
}
