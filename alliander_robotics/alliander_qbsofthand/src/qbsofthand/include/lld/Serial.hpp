// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once
#include <boost/asio/io_service.hpp>
#include <boost/asio/serial_port.hpp>
#include <string>

/**
 * @brief Provides synchronous access to a Boost.Asio serial port.
 *
 * This class opens a serial device with 8 data bits, no parity, one stop bit,
 * no flow control, and a caller-selected baud rate. Its copy constructor is
 * deleted because each instance owns a distinct serial-port connection.
 */
class Serial {
 public:
  /**
   * @brief Construct and open a serial port.
   *
   * @throws std::runtime_error if the serial port fails to open.
   *
   * @param port_path Device path or name of the serial port.
   * @param baud_rate Communication speed in bits per second.
   */
  Serial(const std::string& port_path, uint32_t baud_rate);

  /**
   * @brief Reopen this object using the configuration of another Serial.
   *
   * @param other Serial object whose port path and baud rate are copied.
   * @return Serial& Reference to this object.
   */
  Serial& operator=(Serial const&);

  /**
   * @brief Copy construction is disabled because the serial port is owned.
   */
  Serial(const Serial&) = delete;

  /**
   * @brief Close the serial port if it is open.
   */
  virtual ~Serial();

  /**
   * @brief Open or reopen a serial port with the requested configuration.
   *
   * @throws std::runtime_error if the serial port fails to open.
   *
   * @param port_path Device path or name of the serial port.
   * @param baud_rate Communication speed in bits per second.
   */
  void open(const std::string& port_path, uint32_t baud_rate);

  /**
   * @brief Write a message to the opened serial port.
   *
   * @param message Message bytes to transmit.
   */
  void write(const std::string& message);

  /**
   * @brief Read one message from the serial buffer.
   *
   * Reading stops at a semicolon, carriage return, or newline, or if the port
   * closes or a read error occurs.
   *
   * @return std::string The text received before the terminating character.
   */
  std::string read();

 private:
  /**
   * @brief Configure the serial port with the specified baud rate.
   *
   * @param baud_rate Communication speed in bits per second.
   */
  void configure_serial(const uint32_t baud_rate);

  /** @brief Boost.Asio service used by the serial-port object. */
  boost::asio::io_service io_service_;
  /** @brief Owned Boost.Asio serial-port connection. */
  boost::asio::serial_port serial_;
  /** @brief Configured serial communication speed in bits per second. */
  uint32_t baud_rate_;
  /** @brief Device path or name of the currently configured serial port. */
  std::string port_path_;
};
