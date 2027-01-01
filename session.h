#pragma once
#include <boost/asio.hpp>
#include<boost/uuid.hpp>
#include <cstddef>
#include <functional>
#include <memory>
#include "MsgNode.h"

#include<boost/asio/co_spawn.hpp>
#include<boost/asio/detached.hpp>

using boost::asio::use_awaitable;
using boost::asio::awaitable;
using boost::asio::detached;
using boost::asio::co_spawn;
namespace this_coro = boost::asio::this_coro;

#if defined(BOOST_ASIO_ENABLE_HANDLER_TRACKING)
# define use_awaitable \
  boost::asio::use_awaitable_t(__FILE__, __LINE__, __PRETTY_FUNCTION__)
#endif

class MsgNode;
class Session :public std::enable_shared_from_this<Session>{
public:
    explicit Session(boost::asio::io_context& ioc) :
     _socket(ioc) ,
    _b_close(false)
    {
        boost::uuids::uuid a_uuid=boost::uuids::random_generator()();
        _recv_head_node = std::make_shared<RecvNode>(HEAD_TOTAL_LENGTH,0);
        _uuid=boost::uuids::to_string(a_uuid);
    }

    boost::asio::ip::tcp::socket& socket() { return _socket; }
    void start();
    std::string getUuid();
    void setClearSession(std::function<void(const std::string&)> cb);
    void send(const char* msg,short max_length,short msg_id);
    void close();

private:
    void handle_write(const boost::system::error_code& error, size_t bytes_transferred,std::shared_ptr<Session> _self_shared);
    //消息最大长度
    enum{
        max_length = 1024*2
    };
    char _data[max_length];
    boost::asio::ip::tcp::socket _socket;
    std::string _uuid;
    std::queue<std::shared_ptr<MsgNode>> _send_que;
    std::mutex _send_lock;
    std::function<void(const std::string&)> _clearSession=nullptr;
        //接收数据头节点
        std::shared_ptr<RecvNode> _recv_head_node;
        //接收数据消息节点
        std::shared_ptr<RecvNode> _recv_msg_node;
        //是否处理完头部信息
        bool _b_head_parsed;
        //连接是否关闭
        bool _b_close;
};