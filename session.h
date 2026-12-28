#pragma once
#include <boost/asio.hpp>
#include<boost/uuid.hpp>
#include <cstddef>
#include <functional>
#include <memory>
#include "MsgNode.h"
class MsgNode;
class Session :public std::enable_shared_from_this<Session>{
public:
    explicit Session(boost::asio::io_context& ioc) : _socket(ioc), _strand(ioc.get_executor()) {
        boost::uuids::uuid a_uuid=boost::uuids::random_generator()();
        _recv_head_node = std::make_shared<RecvNode>(HEAD_TOTAL_LENGTH,0);
        _uuid=boost::uuids::to_string(a_uuid);
    }

    boost::asio::ip::tcp::socket& socket() { return _socket; }
    void start();
    std::string getUuid();
    void setClearSession(std::function<void(const std::string&)> cb);
    void send(const char* msg,short max_length,short msg_id);

private:
    void handle_write(const boost::system::error_code& error, size_t bytes_transferred,std::shared_ptr<Session> _self_shared);

    void handle_head_read(const boost::system::error_code& error, size_t bytes_transferred,std::shared_ptr<Session> _self_shared);
    void handle_message_read(const boost::system::error_code& error, size_t bytes_transferred,std::shared_ptr<Session> _self_shared);
    //消息最大长度
    enum{
        max_length = 1024*2
    };
    char _data[max_length];
    boost::asio::ip::tcp::socket _socket;
    boost::asio::strand<boost::asio::io_context::executor_type> _strand;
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
};