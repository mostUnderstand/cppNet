#include"server.h"
#include <utility>
Server::Server(boost::asio::io_context& ioc,short port):ioc(ioc),
//绑定 0.0.0.0:port 监听端口
_acceptor(ioc,boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(),port)){
    start_accept();
}
void Server::start_accept(){
    auto& session_ioc = AsioIOServicePool::GetInstance()->GetIOService();
std::shared_ptr<Session> new_session = std::make_shared<Session>(session_ioc);
    new_session->setClearSession(
        [this](const std::string& uuid) { ClearSession(uuid); });
    _acceptor.async_accept(new_session->socket(),
    std::bind(&Server::handle_accept,this,new_session,std::placeholders::_1));
}
void Server::handle_accept(std::shared_ptr<Session> new_session,const boost::system::error_code& error){
    if(!error){
        {
            std::lock_guard<std::mutex> lock(_mutex);
            _sessions.insert(std::make_pair(new_session->getUuid(), new_session));
        }
        new_session->start();
    }
    else {
    /*
    */
    }
    start_accept();
}