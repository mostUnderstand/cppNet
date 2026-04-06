#include"server.h"
Server::Server(boost::asio::io_context& ioc,short port):ioc(ioc),
_acceptor(ioc,boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(),port)){
    start_accept();
}
void Server::start_accept(){
    Session* new_session=new Session(ioc);
    _acceptor.async_accept(new_session->socket(),
    std::bind(&Server::handle_accept,this,new_session,std::placeholders::_1));
}
void Server::handle_accept(Session* new_session,const boost::system::error_code& error){
    if(!error){
        new_session->start();
    }
    else {
    delete new_session;
    }
    start_accept();
}