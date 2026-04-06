#pragma once

#include <boost/asio.hpp>

class Session {
public:
    explicit Session(boost::asio::io_context& ioc) : _socket(ioc) {}

    boost::asio::ip::tcp::socket& socket() { return _socket; }
    void start();


private:
    void handle_read(const boost::system::error_code& error, size_t bytes_transferred);
    void handle_write(const boost::system::error_code& error, size_t bytes_transferred);
    enum{
        max_length = 1024
    };
    char _data[max_length];
    boost::asio::ip::tcp::socket _socket;
};