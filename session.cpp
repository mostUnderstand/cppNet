#include "session.h"
#include <cstddef>
#include <cstring>
#include <iostream>
#include <memory>
#include <mutex>
void Session::start() {
  memset(_data, 0, max_length);
  _socket.async_read_some(boost::asio::buffer(_data, max_length),
                          std::bind(&Session::handle_read, this,
                                    std::placeholders::_1,
                                    std::placeholders::_2,
                                  shared_from_this()));
}
void Session::handle_read(const boost::system::error_code &error,
                          size_t bytes_transferred,std::shared_ptr<Session> _self_shared) {
  if (!error) {
    std::cout << "server receive data is " << _data << std::endl;
    send(_data, bytes_transferred);
        memset(_data, 0, max_length);
        _socket.async_read_some(boost::asio::buffer(_data, 
          max_length), 
          std::bind(&Session::handle_read,
          this, 
            std::placeholders::_1, std::placeholders::_2, _self_shared));
  } else {
    if(_clearSession!=nullptr)
   _clearSession(_uuid);
  }
}
void Session::handle_write(const boost::system::error_code &error,
                           size_t bytes_transferred,std::shared_ptr<Session> _self_shared) {
  if (!error) {
    std::lock_guard<std::mutex> lock(_send_lock);
        _send_que.pop();
        if (!_send_que.empty()) {
            auto &msgnode = _send_que.front();
            boost::asio::async_write(_socket, boost::asio::buffer(msgnode->_data, msgnode->_max_len),
                std::bind(&Session::handle_write, this, std::placeholders::_1,std::placeholders::_2, _self_shared));
        }
  }else {
    if(_clearSession!=nullptr)
    _clearSession(_uuid);
  }
}
std::string Session::getUuid(){
    return _uuid;
}
void Session::setClearSession(std::function<void(const std::string&)> cb){
    _clearSession=cb;
}
void Session::send(char* msg,int max_length){
   pending=false;
  std::lock_guard<std::mutex> lock(_send_lock);
  if(_send_que.size()>0){
    pending=true;
  }
  _send_que.push(std::make_shared<MsgNode>(msg,max_length));
  if (pending) {
    return;
}
boost::asio::async_write(_socket, boost::asio::buffer(msg, max_length), 
    std::bind(&Session::handle_write, this, std::placeholders::_1,std::placeholders::_2, shared_from_this()));
}