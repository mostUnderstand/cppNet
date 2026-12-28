#include<memory>
#include"session.h"
#include<map>
#include"AsioIOServicePool.h"
class Server{
    public:
    Server(boost::asio::io_context& ioc,short port);
    private:
    void start_accept();
    void handle_accept(std::shared_ptr<Session> new_session,const boost::system::error_code& error);
    boost::asio::io_context& ioc;
    boost::asio::ip::tcp::acceptor _acceptor;
    std::map<std::string,std::shared_ptr<Session>> _sessions;
    void ClearSession(std::string uuid){
        _sessions.erase(uuid);
    }
};