#include "session.h"
#include <cstddef>
#include <cstring>
#include <iostream>
void Session::start() {
  memset(_data, 0, max_length);
  _socket.async_read_some(boost::asio::buffer(_data, max_length),
                          std::bind(&Session::handle_read, this,
                                    std::placeholders::_1,
                                    std::placeholders::_2));
}
void Session::handle_read(const boost::system::error_code &error,
                          size_t bytes_transferred) {
  if (!error) {
    std::cout << "server receive data is " << _data << std::endl;
    boost::asio::async_write(
        _socket, boost::asio::buffer(_data, bytes_transferred),
        std::bind(&Session::handle_write, this, std::placeholders::_1
        ,std::placeholders::_2));
  } else {
    delete this;
  }
}
void Session::handle_write(const boost::system::error_code &error,
                           size_t bytes_transferred) {
  if (!error) {
    memset(_data, 0, max_length);
    _socket.async_read_some(boost::asio::buffer(_data, max_length),
                            std::bind(&Session::handle_read, this,
                                      std::placeholders::_1,
                                      std::placeholders::_2));
  }else {
  delete this;
  }
}