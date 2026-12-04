// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

/***
 *  Software License Agreement: BSD 3-Clause License
 *
 *  Copyright (c) 2019-2023, qbrobotics®
 *  All rights reserved.
 *
 *  Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *  * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 *  * Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 *  * Neither the name of the copyright holder nor the names of its contributors
 * may be used to endorse or promote products derived from this software without
 * specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#ifndef QBSOFTHAND_INDUSTRY_API_H
#define QBSOFTHAND_INDUSTRY_API_H

// standard libraries
#include <memory>
#include <string>

namespace qbsofthand_industry_api {
class qbSoftHandIndustryAPI {
 public:
  /**
   * @brief Construct an API handler with the default connection settings.
   *
   * Initialize the qb SoftHand Industry API handler by opening the proper UDP
   * socket or, if any Elmo device is found, by serial port and test its
   * communication. The constructor try to connect to the qb SoftHand Industry
   * for at most 2 seconds and then returns. Through the method
   * 'isInitialized()' is possible to test whether the initialization succeeded
   * or not. The default IPv4 address used for the UDP socket connection is
   * 192.168.1.110.
   */
  qbSoftHandIndustryAPI();

  /**
   * @brief Construct an API handler with serial debug control.
   *
   * Initialize the qb SoftHand Industry API handler by opening, if any Elmo
   * device is found, a serial port and test its communication. Debug messages
   * are printed on terminal. If serial fails, constructor tries default UDP
   * connection.
   * @param debug_serial True to print serial debug messages, false otherwise.
   */
  explicit qbSoftHandIndustryAPI(const bool &debug_serial);

  /**
   * @brief Construct an API handler using a specific serial port.
   *
   * Initialize the qb SoftHand Industry API handler by opening, at the name
   * indicated, a serial port and tests its communication. If serial fails,
   * constructor tries default UDP connection.
   * @param serial_port_name Name or path of the serial port to use.
   */
  explicit qbSoftHandIndustryAPI(const std::string &serial_port_name);

  /**
   * @brief Construct an API handler using an explicit IP address and timeout.
   *
   * Initialize the qb SoftHand Industry API handler by opening the proper UDP
   * socket and by testing its communication. With the explicit definition of IP
   * address, this method skips the search for serial connection. The
   * constructor try to connect to the qb SoftHand Industry for at most
   * max_timeout seconds and then returns. Through the method 'isInitialized()'
   * is possible to test whether the initialization succeeded or not.
   * @param device_ip The IPv4 address used for the UDP socket connection. It
   * must be a valid IPv4 address.
   * @param max_timeout Time interval for connection in seconds.
   */
  explicit qbSoftHandIndustryAPI(const std::string &device_ip,
                                 const int &max_timeout);

  /**
   * @brief Destroy the API handler and close its connection.
   *
   * Close the UDP socket and perform the proper shutdown procedures.
   */
  virtual ~qbSoftHandIndustryAPI();

  /**
   * @brief Get the actual motor torque.
   *
   * Get the actual qb SoftHand Industry motor torque in percent value w.r.t.
   * the maximum value.
   * @return double Motor torque in percent of the maximum value.
   */
  double getCurrent();

  /**
   * @brief Get the Elmo input voltage.
   *
   * Get the Elmo input Voltage [V].
   * @return double Input voltage in volts.
   */
  double getVoltage();

  /**
   * @brief Get a digital-input position reference.
   *
   * Get the position reference sent to the motor when the digital input is
   * triggered.
   * @param index The index of the digital input (3, 4 or 5).
   * @return int Position reference associated with the selected digital input.
   */
  int getDigitalInputPosition(const int &index);

  /**
   * @brief Get a digital-input velocity reference.
   *
   * Get the velocity reference sent to the motor when the digital input is
   * triggered.
   * @param index The index of the digital input (3, 4 or 5).
   * @return int Velocity reference associated with the selected digital input.
   */
  int getDigitalInputVelocity(const int &index);

  /**
   * @brief Get a digital-input current reference.
   *
   * Get the current reference sent to the motor when the digital input is
   * triggered.
   * @param index The index of the digital input (3, 4 or 5).
   * @return int Current reference associated with the selected digital input.
   */
  int getDigitalInputCurrent(const int &index);

  /**
   * @brief Get the actual motor position.
   *
   * Get the actual qb SoftHand Industry motor position in percent value w.r.t.
   * the maximum value.
   * @return double Motor position in percent of the maximum value.
   */
  double getPosition();

  /**
   * @brief Get the actual motor velocity.
   *
   * Get the actual qb SoftHand Industry motor velocity in percent value w.r.t.
   * the maximum value.
   * @return double Motor velocity in percent of the maximum value.
   */
  double getVelocity();

  /**
   * @brief Get a summary of device information.
   *
   * Get the qb SoftHand Industry device information.
   * @return std::string Text containing the available device statistics.
   */
  std::string getStatistics();

  /**
   * @brief Get all available device information.
   *
   * Get the qb SoftHand Industry full device information.
   * @return std::string Text containing the full device statistics.
   */
  std::string getStatisticsFull();

  /**
   * @brief Get the qb SoftHand Industry serial number.
   *
   * Get the qb SoftHand Industry Serial Number.
   * @return std::string The device serial number.
   */
  std::string getSerialNumber();

  /**
   * @brief Get the Elmo driver serial number.
   *
   * Get the Elmo Driver Serial Number.
   * @return std::string The driver serial number.
   */
  std::string getDeviceSerialNumber();

  /**
   * @brief Get the qb SoftHand Industry firmware version.
   *
   * Get the qb SoftHand Industry FW version.
   * @return std::string The installed firmware version.
   */
  std::string getFirmwareVersion();

  /**
   * @brief Get the UDP connection IP address.
   *
   * Get the qb SoftHand Industry IP address for UDP connection.
   * @return std::string The configured IPv4 address.
   */
  std::string getIPAddress();

  /**
   * @brief Get the UDP connection network mask.
   *
   * Get the qb SoftHand Industry netmask for UDP connection.
   * @return std::string The configured network mask.
   */
  std::string getNetMask();

  /**
   * @brief Get the UDP connection gateway address.
   *
   * Get the qb SoftHand Industry Gateway address for UDP connection.
   * @return std::string The configured gateway IPv4 address.
   */
  std::string getGateWayAddress();

  /**
   * @brief Get the maximum absorbed current threshold.
   *
   * Get the maximum absorbed current from qb SoftHand Industry.
   * @return int Maximum absorbed current threshold.
   */
  int getMaxCurrentThreshold();

  /**
   * @brief Check whether stable-grasp waiting is enabled.
   *
   * Get the parameter that defines whether or not the device waits for the
   * stable grasp .
   * @return bool True when stable-grasp waiting is enabled, false otherwise.
   */
  bool getWaitForStableGrasp();

  /**
   * @brief Get the configured connection mode.
   *
   * Get the connection mode: \p true for Ethercat, \p false for Ethernet.
   * @return bool True for EtherCAT, false for Ethernet.
   */
  bool getEthercatConnection();

  /**
   * @brief Get the SoftHand hand-side configuration.
   *
   * Get the SoftHand Industry model configuration: 0 for Righ-Hand, 1 for
   * Left-Side.
   * @return int 0 for right hand, 1 for left hand.
   */
  int getHandSide();

  /**
   * @brief Set the SoftHand hand-side configuration.
   *
   * Set the SoftHand Industry model configuration.
   * @param is_right True for right hand, false for left hand.
   * @return int 0 on success; -1 if the position is out of range; -3 if
   * communication is lost.
   */
  int setHandSide(const bool &is_right);

  /**
   * @brief Set the device connection mode.
   *
   * Set the connection mode.
   * @param mode True for EtherCAT, false for Ethernet.
   * @return int 0 on success; -1 if the position is out of range; -3 if
   * communication is lost.
   */
  int setEthercatConnection(const bool &mode);

  /**
   * @brief Check whether initialization succeeded.
   *
   * Return true if the initialization procedure has succeeded.
   * @return bool True when initialization succeeded, false otherwise.
   */
  bool isInitialized();

  /**
   * @brief Save non-volatile parameters from RAM to flash memory.
   *
   * The device parameters currently held in RAM are written to persistent
   * flash memory.
   */
  void saveParams();

  /**
   * @brief Set the closure position.
   *
   * Send the given percent-position closure command reference to the qb
   * SoftHand Industry.
   * @param position Percent-position command in the range [0, 100].
   * @return int 0 on success; -1 if the position is out of range; -3 if
   * communication is lost.
   */
  int setClosure(const float &position);

  /**
   * @brief Set closure position, velocity, and current threshold.
   *
   * Send the given percent-position closure command reference to the qb
   * SoftHand Industry, together with the speed reference command and the
   * maximum force that should be applied during the grasp. This is the most
   * complete command to send a reference to the qb SoftHand and should be used
   * for special cases. In normal usage, the simpler version above should be
   * preferred. All the parameters are expressed in percent w.r.t. the maximum
   * possible value.
   * @param position Percent-position command in the range [0, 100].
   * @param velocity Velocity command in the range [12.5, 100] percent.
   * @param current Current threshold in the range [62.5, 100] percent.
   * @return int 0 on success; -1 if at least one of the percent values is out
   * of range; \p -3 if communication is lost.
   */
  int setClosure(const float &position, const float &velocity,
                 const float &current);

  /**
   * @brief Configure the device network addresses.
   *
   * Change the qb SoftHand Industry IPv4 address, network mask and gateway of
   * the device. It is worth noticing that the device should be connected first
   * to use this command.
   * @param net_ip New IPv4 address for the device.
   * @param net_mask New network mask for the device.
   * @param net_gateway New gateway address for the device.
   * @return int 0 on success; -1 if at least one of the given IPv4-format
   * addresses is wrong.
   */
  int setIP(const std::string &net_ip, const std::string &net_mask,
            const std::string &net_gateway);

  /**
   * @brief Configure references for a digital input.
   *
   * Set the position, velocity and current references to send to the motor when
   * the digital input is triggered.
   * @param index Digital input index (3, 4, or 5).
   * @param position Reference position for the motor in the range [0, 3800].
   * @param velocity Reference velocity for the motor in the range [400, 3200].
   * @param current Reference current for the motor in the range [250, 450].
   * @return int 0 on success; -1 if a parameter is out of range; -3 if
   * communication is lost.
   */
  int setDigitalInputParams(const int &index, const int &position,
                            const int &velocity, const int &current);

  /**
   * @brief Configure whether the device waits for stable grasps.
   *
   *  Set the parameter that blocks receiving new commands until the motor is
   * stationary.
   * @param wait True to wait until the motor is stationary, false otherwise.
   * @return int 0 on success.
   */
  int setWaitForStableGrasp(const bool &wait);

  /**
   * @brief Wait until the commanded target position is reached.
   *
   * Wait until the qb SoftHand Industry has reached the commanded position.
   * This method should be called after a \p setClosure one, to wait for the
   * action to be completed.
   * @return int 0 on success; -3 if communication is lost.
   */
  int waitForTargetReached();

  /**
   * @brief Send a raw command to the qb SoftHand Industry.
   *
   * The command is attempted at most \p max_repeats times.
   * @param command Raw command to execute.
   * @param max_repeats Maximum number of attempts to perform.
   * @return int Response status: 0 on success, or a negative value on failure.
   */
  int sendRawCommand(const std::string &command, const int &max_repeats);

 private:
  class Implementation;
  /**
   * @brief Pointer to the private implementation used by this class.
   *
   * Owns the state and platform-specific communication implementation while
   * exposing only the public API declared above.
   */
  std::unique_ptr<Implementation> pimpl_;
};
}  // namespace qbsofthand_industry_api

#endif  // QBSOFTHAND_INDUSTRY_API_H
