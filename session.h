#pragma once

#include <boost/asio.hpp>
#include<boost/uuid.hpp>
#include <cstddef>
#include <functional>
#include <memory>
class MsgNode;
class Session :public std::enable_shared_from_this<Session>{
public:
    explicit Session(boost::asio::io_context& ioc) : _socket(ioc) {
        boost::uuids::uuid a_uuid=boost::uuids::random_generator()();
        _uuid=boost::uuids::to_string(a_uuid);
    }

    boost::asio::ip::tcp::socket& socket() { return _socket; }
    void start();
    std::string getUuid();
    void setClearSession(std::function<void(const std::string&)> cb);


private:
    void handle_read(const boost::system::error_code& error, size_t bytes_transferred,std::shared_ptr<Session> _self_shared);
    void handle_write(const boost::system::error_code& error, size_t bytes_transferred,std::shared_ptr<Session> _self_shared);
    enum{
        max_length = 1024
    };
    char _data[max_length];
    boost::asio::ip::tcp::socket _socket;
    std::string _uuid;
    std::queue<std::shared_ptr<MsgNode>> _send_que;
    void send(char* msg,int max_length);
    std::mutex _send_lock;
    bool pending=false;
    std::function<void(const std::string&)> _clearSession=nullptr;
};
class MsgNode
{
    friend class Session;
public:
    MsgNode(char * msg, int max_len) {
        _data = new char[max_len];
        memcpy(_data, msg, max_len);
    }
    ~MsgNode() {
        delete[] _data;
    }
private:
    int _cur_len;
    int _max_len;
    char* _data;
};