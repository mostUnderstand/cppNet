#pragma once
#include <boost/asio.hpp>

const short HEAD_DATA_LENGTH = 2;
const short HEAD_ID_LENGTH = 2;
const short HEAD_TOTAL_LENGTH=4;

class MsgNode {
public:
  // 接收数据
  MsgNode(short max_len) : _total_len(max_len), _cur_len(0) {
    _data = new char[_total_len + 1]();
    _data[_total_len] = '\0';
  }
  ~MsgNode() { delete[] _data; }
  void clear() {
    ::memset(_data, 0, _total_len);
    _cur_len = 0;
  }

  short _cur_len;
  short _total_len;
  char *_data;
};

class RecvNode : public MsgNode {
public:
  RecvNode(short max_len, short msg_id);
  short _msg_id;
};
// 发送节点
class SendNode : public MsgNode {
public:
  SendNode(const char *msg, short max_len, short msg_id);
  short _msg_id;
};