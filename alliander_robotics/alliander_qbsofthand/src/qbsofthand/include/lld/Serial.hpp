// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#pragma once
#include <boost/asio/io_service.hpp>
#include <boost/asio/serial_port.hpp>
#include <string>

class Serial
{
public:
    /**
   * @brief initializes the serial of port_path on given baud_rate.
   *
   * @throws std::runtime_error if the serial port fails to open.
   *
   * @param port_path
   * @param baud_rate
   */
    Serial(const std::string& port_path, uint32_t baud_rate);

    Serial& operator=(Serial const&);

    Serial(const Serial&) = delete;

    /**
   * @brief closes the serial port if it is open
   */
    virtual ~Serial();

    /**
   * @brief initializes the serial of port_path on given baud_rate.
   *
   * @throws std::runtime_error if the serial port fails to open.
   *
   * @param port_path
   * @param baud_rate
   */
    void open(const std::string& port_path, uint32_t baud_rate);

    /**
   * @brief writes message to serial that is opened.
   *
   * @param message
   */
    void write(const std::string& message);

    /**
   * @brief read the serial buffer
   *
   * @return returns the message read from the serial
   */
    std::string read();

private:
    boost::asio::io_service io_service_;
    boost::asio::serial_port serial_;
    uint32_t baud_rate_;
    std::string port_path_;
};
