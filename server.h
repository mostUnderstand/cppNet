#pragma once
#include <map>
#include <memory>
#include <mutex>
#include "AsioIOServicePool.h"
#include "session.h"

class Server{
    public:
    Server(boost::asio::io_context& ioc,short port);
    private:
    void start_accept();
    void handle_accept(std::shared_ptr<Session> new_session,const boost::system::error_code& error);
    boost::asio::io_context& ioc;
    boost::asio::ip::tcp::acceptor _acceptor;
    std::map<std::string,std::shared_ptr<Session>> _sessions;
    std::mutex _mutex;
    void ClearSession(const std::string& uuid){
        std::lock_guard<std::mutex> lock(_mutex);
        _sessions.erase(uuid);
    }
};