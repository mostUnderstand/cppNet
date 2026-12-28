#include "session.h"
#include "LogicNode.h"
#include "LogicSystem.h"
#include "MsgNode.h"
#include <cstddef>
#include <cstring>
#include <iostream>
#include <memory>
#include <mutex>
const int MAX_SEND_QUE_SIZE = 1000;
void Session::start() {
  memset(_data, 0, max_length);
  auto self = shared_from_this();
  boost::asio::post(_strand, [this, self]() {
    boost::asio::async_read(_socket, boost::asio::buffer(_recv_head_node->_data, HEAD_TOTAL_LENGTH),
                            boost::asio::bind_executor(_strand,
                            std::bind(&Session::handle_head_read, this,
                                      std::placeholders::_1,
                                      std::placeholders::_2, self)));
  });
}
void Session::handle_write(const boost::system::error_code &error,
                           size_t bytes_transferred,
                           std::shared_ptr<Session> _self_shared) {
  if (!error) {
    std::lock_guard<std::mutex> lock(_send_lock);
    _send_que.pop();
    if (!_send_que.empty()) {
      auto &msgnode = _send_que.front();
      boost::asio::async_write(
          _socket, boost::asio::buffer(msgnode->_data, msgnode->_total_len),
          boost::asio::bind_executor(_strand,
          std::bind(&Session::handle_write, this, std::placeholders::_1,
                    std::placeholders::_2, _self_shared)));
    }
  } else {
    if (_clearSession != nullptr)
      _clearSession(_uuid);
  }
}
std::string Session::getUuid() { return _uuid; }
void Session::setClearSession(std::function<void(const std::string &)> cb) {
  _clearSession = cb;
}
void Session::send(const char* msg,short max_length,short msg_id) {
  std::lock_guard<std::mutex> lock(_send_lock);
  if (_send_que.size() >= MAX_SEND_QUE_SIZE) {
    std::cout << "send queue is full" << std::endl;
    return;
  }

  _send_que.push(std::make_shared<SendNode>(msg, max_length, msg_id));
  // 入队后长度为 1，说明当前没有正在发送的包，由这次 send 启动写
  if (_send_que.size() > 1) {
    return;
  }
  auto self = shared_from_this();
  boost::asio::post(_strand, [this, self]() {
    std::lock_guard<std::mutex> lock(_send_lock);
    if (_send_que.empty()) {
      return;
    }
    boost::asio::async_write(
        _socket,
        boost::asio::buffer(_send_que.front()->_data,
                            _send_que.front()->_total_len),
        boost::asio::bind_executor(_strand,
        std::bind(&Session::handle_write, this, std::placeholders::_1,
                  std::placeholders::_2, self)));
  });
}
void Session::handle_head_read(const boost::system::error_code &error,
                               size_t bytes_transferred,
                               std::shared_ptr<Session> _self_shared) {
  if (!error) {
    // 读到的数据小于头部大小
    if (bytes_transferred < HEAD_TOTAL_LENGTH) {
      std::cout << "read head lenth error" << std::endl;
      _socket.close();
      _clearSession(_uuid);
      return;
    }
    //接收头部
    short data_id = 0;
    short data_len = 0;
    memcpy(&data_id, _recv_head_node->_data, HEAD_ID_LENGTH);
    memcpy(&data_len, _recv_head_node->_data + HEAD_ID_LENGTH, HEAD_DATA_LENGTH);
    data_id = boost::asio::detail::socket_ops::network_to_host_short(data_id);
    data_len = boost::asio::detail::socket_ops::network_to_host_short(data_len);
    _recv_head_node->_msg_id=data_id;
    _recv_msg_node = std::make_shared<RecvNode>(data_len,data_id);
    std::cout<<"data_id is "<<data_id<<std::endl;
    std::cout<<"data_len is "<<data_len<<std::endl;
    if(data_len>max_length){
      std::cout << "message length is too long" << std::endl;
      _socket.close();
      _clearSession(_uuid);
      return;
    }
    boost::asio::async_read(_socket, boost::asio::buffer(_recv_msg_node->_data, _recv_msg_node->_total_len),
                            boost::asio::bind_executor(_strand,
                            std::bind(&Session::handle_message_read, this, std::placeholders::_1,
                                      std::placeholders::_2, shared_from_this())));
  } else if (error == boost::asio::error::eof) {
    // 正常现象：客户端主动断开了连接
    std::cout << "客户端已正常断开连接。" << std::endl;
    // 执行清理工作，比如把这个 session 从连接池里删掉，关闭 socket 等
  }
  else {
    std::cout << "handle read failed, error is " << error.what() << std::endl;
    _socket.close();
    _clearSession(_uuid);
  }
}
void Session::handle_message_read(const boost::system::error_code &error,
                                  size_t bytes_transferred,
                                  std::shared_ptr<Session> _self_shared) {
  if(!error){
    std::cout<<"handle message read success"<<std::endl;
    _recv_msg_node->_data[_recv_msg_node->_total_len] = '\0';
    std::cout<<"recv message is "<<_recv_msg_node->_data<<std::endl;

    _recv_msg_node->_cur_len = static_cast<short>(bytes_transferred);
    LogicSystem::GetInstance()->PostMsgToQue(
        std::make_shared<LogicNode>(shared_from_this(), _recv_msg_node));
    _recv_head_node->clear();
    boost::asio::async_read(_socket, boost::asio::buffer(_recv_head_node->_data, HEAD_TOTAL_LENGTH),
                            boost::asio::bind_executor(_strand,
                            std::bind(&Session::handle_head_read, this, std::placeholders::_1,
                                      std::placeholders::_2, shared_from_this())));
  }
  else{
    std::cout << "handle read failed, error is " << error.what() << std::endl;
    _socket.close();
    _clearSession(_uuid);
  }
}