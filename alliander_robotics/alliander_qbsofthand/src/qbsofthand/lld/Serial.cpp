// # SPDX-FileCopyrightText: Alliander N. V.
//
// # SPDX-License-Identifier: Apache-2.0

#include "lld/Serial.hpp"

#include <boost/asio.hpp>
#include <iostream>

Serial::Serial(const std::string& port_path, const uint32_t baud_rate)
    : serial_(boost::asio::serial_port(io_service_, port_path)),
      baud_rate_(baud_rate),
      port_path_(port_path)
{
    serial_.set_option(boost::asio::serial_port_base::baud_rate(baud_rate));
    serial_.set_option(boost::asio::serial_port::flow_control(
        boost::asio::serial_port::flow_control::none));
    serial_.set_option(
        boost::asio::serial_port::parity(boost::asio::serial_port::parity::none));
    serial_.set_option(boost::asio::serial_port::stop_bits(
        boost::asio::serial_port::stop_bits::one));
    serial_.set_option(boost::asio::serial_port::character_size(
        boost::asio::serial_port::character_size(8)));
}

Serial& Serial::operator=(Serial const& other)
{
    if (this != &other)
    {
        serial_ = boost::asio::serial_port(io_service_, other.port_path_);
        serial_.set_option(
            boost::asio::serial_port_base::baud_rate(other.baud_rate_));
        serial_.set_option(boost::asio::serial_port::flow_control(
            boost::asio::serial_port::flow_control::none));
        serial_.set_option(boost::asio::serial_port::parity(
            boost::asio::serial_port::parity::none));
        serial_.set_option(boost::asio::serial_port::stop_bits(
            boost::asio::serial_port::stop_bits::one));
        serial_.set_option(boost::asio::serial_port::character_size(
            boost::asio::serial_port::character_size(8)));
    }

    return *this;
}

Serial::~Serial()
{
    if (serial_.is_open())
    {
        serial_.close();
    }
}

void Serial::open(const std::string& port_path, const uint32_t baud_rate)
{
    if (serial_.is_open())
    {
        serial_.close();
    }
    serial_ = boost::asio::serial_port(io_service_, port_path);
    baud_rate_ = baud_rate;
    port_path_ = port_path;
    serial_.set_option(boost::asio::serial_port_base::baud_rate(baud_rate));
    serial_.set_option(boost::asio::serial_port::flow_control(
        boost::asio::serial_port::flow_control::none));
    serial_.set_option(
        boost::asio::serial_port::parity(boost::asio::serial_port::parity::none));
    serial_.set_option(boost::asio::serial_port::stop_bits(
        boost::asio::serial_port::stop_bits::one));
    serial_.set_option(boost::asio::serial_port::character_size(
        boost::asio::serial_port::character_size(8)));
}

void Serial::write(const std::string& message)
{
    if (serial_.is_open())
    {
        boost::asio::streambuf b;
        std::ostream os(&b);
        os << message;
        boost::asio::write(serial_, b.data());
        os.flush();
    }
}

std::string Serial::read()
{
    char c = 0;
    std::string result;
    while (serial_.is_open())
    {
        try
        {
            boost::asio::read(serial_, boost::asio::buffer(&c, 1));
            if (c == ';' || c == '\r' || c == '\n')
            {
                if (!result.empty())
                {
                    break;
                }
            }
            else
            {
                result += c;
            }
        }
        catch (...)
        {
            break;
        }
    }
    return result;
}
