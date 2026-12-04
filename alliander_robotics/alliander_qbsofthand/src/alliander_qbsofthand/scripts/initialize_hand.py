#!/usr/bin/env python3
# SPDX-FileCopyrightText: Alliander N. V.
#
# SPDX-License-Identifier: Apache-2.0

import rclpy
from hld_interfaces.srv import InitQBSoftHand
from rclpy.node import Node


class HandInitializer(Node):
    """Initialize the qb SoftHand through its HLD service."""

    def __init__(self) -> None:
        super().__init__("hand_initializer")
        self.declare_parameter("device_name", "/dev/ttyACM0")
        self.declare_parameter("baud_rate", 19200)
        self.client = self.create_client(InitQBSoftHand, "init_qbsofthand")
        self.request_pending = False
        self.retry_timer = self.create_timer(1.0, self.initialize)

    def initialize(self) -> None:
        """Retry initialization until the server confirms the hand is ready."""
        if self.request_pending or not self.client.service_is_ready():
            return

        request = InitQBSoftHand.Request()
        request.device_name = self.get_parameter("device_name").value
        request.baud_rate = self.get_parameter("baud_rate").value
        self.request_pending = True
        future = self.client.call_async(request)
        future.add_done_callback(self.handle_response)

    def handle_response(self, future) -> None:
        self.request_pending = False
        try:
            response = future.result()
        except Exception as error:
            self.get_logger().error(f"Hand initialization request failed: {error}")
            return

        if response.success:
            self.get_logger().info(response.message)
            self.retry_timer.cancel()
            rclpy.shutdown()
        else:
            self.get_logger().warning(
                f"Hand initialization failed; retrying: {response.message}"
            )


def main() -> None:
    rclpy.init()
    node = HandInitializer()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == "__main__":
    main()
