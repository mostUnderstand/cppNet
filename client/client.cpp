#include <cstddef>
#include <exception>
#include<iostream>
#include<boost/asio.hpp>
using namespace boost::asio::ip;
const int MAX_LENGTH=1024*2;
const int HEAD_LENGTH=2;
int main(){
    try{
        boost::asio::io_context ioc;
        
        tcp::endpoint remote_ep(boost::asio::ip::make_address("127.0.0.1"),10086);
        tcp::socket sock(ioc);
        boost::system::error_code error=boost::asio::error::host_not_found;
        (void)sock.connect(remote_ep,error);
        if(error){
            std::cout<<"connect failed,code is"<<error.value()<<"error msg is"<<error.message();
            return 0;
        }
        std::cout<<"Enter message: ";
        char request[MAX_LENGTH];
        std::cin.getline(request,MAX_LENGTH);
        short request_length=strlen(request);
        request_length=boost::asio::detail::socket_ops::host_to_network_short(request_length);
        char send_data[MAX_LENGTH];
        memcpy(send_data, &request_length, HEAD_LENGTH);
        memcpy(send_data+2,request,strlen(request));
        boost::asio::write(sock,boost::asio::buffer(send_data,strlen(request)+2));
        //读取两次 长度 消息内容
        char reply_head[HEAD_LENGTH]; 
        short reply_length=boost::asio::read(sock,boost::asio::buffer(reply_head,HEAD_LENGTH));
        reply_length=boost::asio::detail::socket_ops::network_to_host_short(reply_length);
        short msglen=0;
        memcpy(&msglen,reply_head,HEAD_LENGTH);
        msglen=boost::asio::detail::socket_ops::network_to_host_short(msglen);
        char msg[MAX_LENGTH]={0};
        short msg_length=boost::asio::read(sock,boost::asio::buffer(msg,msglen));
        msg_length=boost::asio::detail::socket_ops::network_to_host_short(msg_length);
        std::cout<<"Reply is :";
        std::cout.write(msg,msg_length);
        std::cout<<"len is "<<msglen<<'\n';
        std::cout<<'\n';
    }
    catch(std::exception& e){
        std::cerr<<"Exception:"<<e.what()<<'\n';
    }
}