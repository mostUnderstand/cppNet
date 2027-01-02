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
  auto self = shared_from_this();
  // 开启接收协程
  co_spawn(
      _socket.get_executor(),
      [this, self]() -> awaitable<void> {
        try {
          while (!_b_close) {
            _recv_head_node->clear();
            std::size_t n = co_await boost::asio::async_read(
                _socket,
                boost::asio::buffer(_recv_head_node->_data, HEAD_TOTAL_LENGTH),
                use_awaitable);

            if (n == 0) {
              std::cout << "receive peer closed\n";
              close();
              co_return;
            }

            // 获取头部数据
            short msg_id = 0;
            std::memcpy(&msg_id, _recv_head_node->_data, HEAD_ID_LENGTH);
            msg_id =
                boost::asio::detail::socket_ops::network_to_host_short(msg_id);
            if (msg_id > max_length) {
              std::cout << "invalid msg_id is " << msg_id << endl;
              close();
              co_return;
            }
            short msg_len = 0;
            std::memcpy(&msg_len, _recv_head_node->_data + HEAD_ID_LENGTH,
                        HEAD_DATA_LENGTH);
            msg_len =
                boost::asio::detail::socket_ops::network_to_host_short(msg_len);

            if (msg_len > max_length) {
              std::cout << "invalid msg_len is " << msg_len << endl;
              close();
              co_return;
            }
            _recv_msg_node = std::make_shared<RecvNode>(msg_len, msg_id);

            // 读出包体
            n = co_await boost::asio::async_read(
                _socket,
                boost::asio::buffer(_recv_msg_node->_data,
                                    _recv_msg_node->_total_len),
                use_awaitable);

            if (n == 0) {
              std::cout << "receive peer closed\n";
              close();
              co_return;
            }
            _recv_msg_node->_cur_len = static_cast<short>(n);
            _recv_msg_node->_data[_recv_msg_node->_total_len] = '\0';
            std::cout << "receive data is " << _recv_msg_node->_data
                      << std::endl;

            // 投递给逻辑线程
            LogicSystem::GetInstance()->PostMsgToQue(
                std::make_shared<LogicNode>(shared_from_this(),
                                            _recv_msg_node));
          }
        } catch (std::exception &e) {
          std::cout << "exception is " << e.what() << endl;
          close();
        }
      },
      detached);
}
void Session::handle_write(const boost::system::error_code &error,
                           size_t bytes_transferred,
                           std::shared_ptr<Session> _self_shared) {
  if (!error) {
  std::unique_lock<std::mutex> lock(_send_lock);
    _send_que.pop();
    if (!_send_que.empty()) {
      auto &msgnode = _send_que.front();
      lock.unlock();
      boost::asio::async_write(
          _socket, boost::asio::buffer(msgnode->_data, msgnode->_total_len),
          std::bind(&Session::handle_write, this, std::placeholders::_1,
                    std::placeholders::_2, _self_shared));
    }
  } else {
    close();
  }
}
std::string Session::getUuid() { return _uuid; }
void Session::setClearSession(std::function<void(const std::string &)> cb) {
  _clearSession = cb;
}
void Session::send(const char *msg, short max_length, short msg_id) {
  std::lock_guard<std::mutex> lock(_send_lock);
  if (_b_close)
    return;
  if (_send_que.size() >= MAX_SEND_QUE_SIZE) {
    std::cout << "send queue is full" << std::endl;
    return;
  }

  _send_que.push(std::make_shared<SendNode>(msg, max_length, msg_id));
  // 入队后长度为 1，说明当前没有正在发送的包，由这次 send 启动写
  if (_send_que.size() > 1) {
    return;
  }
  boost::asio::async_write(
      _socket,
      boost::asio::buffer(_send_que.front()->_data,
                          _send_que.front()->_total_len),
      std::bind(&Session::handle_write, this, std::placeholders::_1,
                std::placeholders::_2, shared_from_this()));
}
void Session::close() {
  std::function<void(const std::string &)> clear_cb;
  {
    std::lock_guard<std::mutex> lock(_send_lock);
    if (_b_close)
      return;
    _b_close = true;
    boost::system::error_code ec;
    _socket.close(ec);
    clear_cb = std::move(_clearSession);
  }
  if (clear_cb)
    clear_cb(_uuid);
}