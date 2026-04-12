#pragma once
const int HEAD_LENGTH=2;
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
        _recv_head_node = std::make_shared<MsgNode>(HEAD_LENGTH);
    }

    boost::asio::ip::tcp::socket& socket() { return _socket; }
    void start();
    std::string getUuid();
    void setClearSession(std::function<void(const std::string&)> cb);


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
    std::string _uuid;
    std::queue<std::shared_ptr<MsgNode>> _send_que;
    void send(char* msg,int max_length);
    std::mutex _send_lock;
    bool pending=false;
    std::function<void(const std::string&)> _clearSession=nullptr;
        //接收数据头节点
        std::shared_ptr<MsgNode> _recv_head_node;
        //接收数据消息节点
        std::shared_ptr<MsgNode> _recv_msg_node;
        //是否处理完头部信息
        bool _b_head_parsed;
};
class MsgNode
{
    friend class Session;
public:
    //发送数据
    MsgNode(char * msg, int max_len):_total_len(max_len+HEAD_LENGTH) ,_cur_len(0){
        _data = new char[max_len+1];
        //转换字节序
        int max_len_host=boost::asio::detail::socket_ops::network_to_host_short(max_len);
        //写入消息长度
        memcpy(_data, &max_len_host, HEAD_LENGTH);
        //写入消息
        memcpy(_data+HEAD_LENGTH,msg,max_len);
        _data[_total_len]='\0';
    }
    //接收数据
    MsgNode(short max_len):_total_len(max_len) ,_cur_len(0){
        _data=new char[_total_len+1];
    }
    ~MsgNode() {
        delete[] _data;
    }
    void clear(){
        ::memset(_data,0,_total_len);
        _cur_len=0;
    }
private:
    int _cur_len;
    short _total_len;
    char* _data;
};