#include <boost/asio.hpp>
#include <cstddef>
#include <cstring>
#include <exception>
#include <iostream>
#include <string>

using namespace boost::asio::ip;

const int MAX_LENGTH = 1024 * 2;

const short HEAD_DATA_LENGTH = 2;
const short HEAD_ID_LENGTH = 2;
const short HEAD_TOTAL_LENGTH = 4;
const short MSG_HELLO_WORD = 1001;

int main() {
  try {
    boost::asio::io_context ioc;

    tcp::endpoint remote_ep(boost::asio::ip::make_address("127.0.0.1"), 10086);
    tcp::socket sock(ioc);
    boost::system::error_code error = boost::asio::error::host_not_found;
    (void)sock.connect(remote_ep, error);
    if (error) {
      std::cout << "connect failed, code is " << error.value()
                << " error msg is " << error.message();
      return 0;
    }

    std::cout << "Enter message: ";
    char request[MAX_LENGTH];
    std::cin.getline(request, MAX_LENGTH);

    std::string payload =
        std::string(R"({"id":1001,"data":")") + request + R"("})";
    if (payload.size() > MAX_LENGTH - HEAD_TOTAL_LENGTH) {
      std::cout << "message too long" << std::endl;
      return 0;
    }
    //字节序转换 本地 -> 网络
    short msg_id = boost::asio::detail::socket_ops::host_to_network_short(
        MSG_HELLO_WORD);
    short payload_len = boost::asio::detail::socket_ops::host_to_network_short(
        static_cast<short>(payload.size()));

    char send_data[MAX_LENGTH];
    memcpy(send_data, &msg_id, HEAD_ID_LENGTH);
    memcpy(send_data + HEAD_ID_LENGTH, &payload_len, HEAD_DATA_LENGTH);
    memcpy(send_data + HEAD_TOTAL_LENGTH, payload.c_str(), payload.size());
    boost::asio::write(sock, boost::asio::buffer(send_data,
                                                   HEAD_TOTAL_LENGTH + payload.size()));

    char reply_head[HEAD_TOTAL_LENGTH];
    short reply_id = 0;
    short reply_length = 0;
    boost::asio::read(sock, boost::asio::buffer(reply_head, HEAD_TOTAL_LENGTH));
    memcpy(&reply_id, reply_head, HEAD_ID_LENGTH);
    reply_id =
        boost::asio::detail::socket_ops::network_to_host_short(reply_id);
    memcpy(&reply_length, reply_head + HEAD_ID_LENGTH, HEAD_DATA_LENGTH);
    reply_length =
        boost::asio::detail::socket_ops::network_to_host_short(reply_length);

    std::cout << "reply_id is " << reply_id << '\n';
    std::cout << "reply_length is " << reply_length << '\n';
    char reply_data[MAX_LENGTH] = {0};
    boost::asio::read(sock, boost::asio::buffer(reply_data, reply_length));
    std::cout << "Reply is :";
    std::cout.write(reply_data, reply_length);
    std::cout << '\n';
  } catch (std::exception &e) {
    std::cerr << "Exception:" << e.what() << '\n';
  }
}
