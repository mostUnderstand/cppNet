#include "session.h"
#include <cstddef>
#include <cstring>
#include <iostream>
#include <memory>
#include <mutex>
const int MAX_SEND_QUE_SIZE=1000;
void Session::start() {
  memset(_data, 0, max_length);
  _socket.async_read_some(boost::asio::buffer(_data, max_length),
                          std::bind(&Session::handle_read, this,
                                    std::placeholders::_1,
                                    std::placeholders::_2,
                                  shared_from_this()));
}
void Session::handle_read(const boost::system::error_code &error,
                          size_t bytes_transferred,std::shared_ptr<Session> _self_shared) {
  // if (!error) {
  //   std::cout << "server receive data is " << _data << std::endl;
  //   send(_data, bytes_transferred);
  //       memset(_data, 0, max_length);
  //       _socket.async_read_some(boost::asio::buffer(_data, 
  //         max_length), 
  //         std::bind(&Session::handle_read,
  //         this, 
  //           std::placeholders::_1, std::placeholders::_2, _self_shared));
  // } else {
  //   if(_clearSession!=nullptr)
  //  _clearSession(_uuid);
  // }
  if(!error){
    int copy_len=0;
    while(bytes_transferred>0){



      //头部未处理
      if(!_b_head_parsed){
        //收到的数据小于头部大小 ,直接拷贝
        if(bytes_transferred+_recv_head_node->_cur_len<HEAD_LENGTH){
          memcpy(_recv_head_node->_data+_recv_head_node->_cur_len,_data+copy_len,bytes_transferred);
          _recv_head_node->_cur_len+=bytes_transferred;
          ::memset(_data+copy_len,0,max_length);
          //继续接收数据
          _socket.async_read_some(boost::asio::buffer(_data, max_length),
                          std::bind(&Session::handle_read, this,
                                    std::placeholders::_1,
                                    std::placeholders::_2,
                                  shared_from_this()));
          return;
        }



        //收到的数据大于头部大小 
        //头部剩余未复制的长度
        int head_remain=HEAD_LENGTH-_recv_head_node->_cur_len;
        //拷贝头部数据
        memcpy(_recv_head_node->_data+_recv_head_node->_cur_len,_data+copy_len,head_remain);
        _recv_head_node->_cur_len+=head_remain;
        //更新已处理的data长度和剩余未处理的长度
        copy_len+=head_remain;
        bytes_transferred-=head_remain;


        //解析头部数据 消息长度
        short data_len=0;
        memcpy(&data_len,_recv_head_node->_data,HEAD_LENGTH);
        //将网络字节序转换为主机字节序
        data_len=boost::asio::detail::socket_ops::network_to_host_short(data_len);
        std::cout<<"data_len is "<<data_len<<'\n';
        if(data_len>max_length){
          std::cout<<"message length is too long"<<std::endl;
          _clearSession(_uuid);
          return;
        }
        //创建消息内容节点
        _recv_msg_node=std::make_shared<MsgNode>(data_len);


        //收到的数据小于消息长度 直接拷贝
        if(bytes_transferred<data_len){
          memcpy(_recv_msg_node->_data+_recv_msg_node->_cur_len,_data+copy_len,bytes_transferred);
          _recv_msg_node->_cur_len+=bytes_transferred;
          ::memset(_data,0,max_length);
          //继续接收数据
          _socket.async_read_some(boost::asio::buffer(_data, max_length),
                          std::bind(&Session::handle_read, this,
                                    std::placeholders::_1,
                                    std::placeholders::_2,
                                  shared_from_this()));
                                  _b_head_parsed=true;
                                  return;
        };
        memcpy(_recv_msg_node->_data+_recv_msg_node->_cur_len,_data+copy_len,data_len);
        _recv_msg_node->_cur_len+=data_len;
        copy_len+=data_len;
        bytes_transferred -= data_len;

        _recv_msg_node->_data[_recv_msg_node->_total_len] = '\0';
        std::cout<<"recv message is "<<_recv_msg_node->_data<<'\n';
         //此处可以调用Send发送测试
         send(_recv_msg_node->_data, _recv_msg_node->_total_len);
        //继续轮询剩余未处理数据
        _b_head_parsed = false;
        _recv_head_node->clear();

        if(bytes_transferred<=0){
          ::memset(_data,0,max_length);
          _socket.async_read_some(boost::asio::buffer(_data, max_length),
                          std::bind(&Session::handle_read, this,
                                    std::placeholders::_1,
                                    std::placeholders::_2,
                                  shared_from_this()));
          return;
        }
        continue;
      }
      //头部已经处理，处理上次未接受完的消息数据

      //接收的数据不足剩余未处理的
      int reamain_msg=_recv_msg_node->_total_len-_recv_msg_node->_cur_len;
      //接收的数据不足剩余未处理的
      if(bytes_transferred<reamain_msg){
        memcpy(_recv_msg_node->_data+_recv_msg_node->_cur_len,_data+copy_len,bytes_transferred);
        _recv_msg_node->_cur_len+=bytes_transferred;
        ::memset(_data,0,max_length);
        //继续接收数据
        _socket.async_read_some(boost::asio::buffer(_data, max_length),
                        std::bind(&Session::handle_read, this,
                                  std::placeholders::_1,
                                  std::placeholders::_2,
                                shared_from_this()));
                              return;
      }
      memcpy(_recv_msg_node->_data+_recv_msg_node->_cur_len,_data+copy_len,reamain_msg);
      _recv_msg_node->_cur_len+=reamain_msg;
      copy_len+=reamain_msg;
      bytes_transferred -= reamain_msg;
      _recv_msg_node->_data[_recv_msg_node->_total_len] = '\0';
      std::cout<<"recv message is "<<_recv_msg_node->_data<<'\n';
       //此处可以调用Send发送测试
       send(_recv_msg_node->_data, _recv_msg_node->_total_len);
      //继续轮询剩余未处理数据
      _b_head_parsed = false;
      _recv_head_node->clear();

      if(bytes_transferred<=0){
        ::memset(_data,0,max_length);
        _socket.async_read_some(boost::asio::buffer(_data, max_length),
                        std::bind(&Session::handle_read, this,
                                  std::placeholders::_1,
                                  std::placeholders::_2,
                                shared_from_this()));
          return;
        }
        continue;
      
    }
  }else{
    std::cout<<"handle read error"<<' '<<error.what()<<std::endl;
    _socket.close();
    _clearSession(_uuid);
  }
}
void Session::handle_write(const boost::system::error_code &error,
                           size_t bytes_transferred,std::shared_ptr<Session> _self_shared) {
  if (!error) {
    std::lock_guard<std::mutex> lock(_send_lock);
        _send_que.pop();
        if (!_send_que.empty()) {
            auto &msgnode = _send_que.front();
            boost::asio::async_write(_socket, boost::asio::buffer(msgnode->_data, msgnode->_total_len),
                std::bind(&Session::handle_write, this, std::placeholders::_1,std::placeholders::_2, _self_shared));
        }
  }else {
    if(_clearSession!=nullptr)
    _clearSession(_uuid);
  }
}
std::string Session::getUuid(){
    return _uuid;
}
void Session::setClearSession(std::function<void(const std::string&)> cb){
    _clearSession=cb;
}
void Session::send(char* msg,int max_length){
   pending=false;
  std::lock_guard<std::mutex> lock(_send_lock);
  int send_que_size=_send_que.size();
  if(send_que_size>=MAX_SEND_QUE_SIZE){
    std::cout<<"send queue is full"<<std::endl;
    return;
  }
  if(_send_que.size()>0){
    pending=true;
  }
  _send_que.push(std::make_shared<MsgNode>(msg,max_length));
  if (pending) {
    return;
  }
boost::asio::async_write(_socket, boost::asio::buffer(_send_que.front()->_data, _send_que.front()->_total_len), 
    std::bind(&Session::handle_write, this, std::placeholders::_1,std::placeholders::_2, shared_from_this()));
}