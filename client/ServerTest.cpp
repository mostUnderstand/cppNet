#include <boost/asio.hpp>
#include <boost/asio/co_spawn.hpp>
#include <csignal>
#include <cstddef>
#include <exception>
#include <iostream>

using boost::asio::awaitable;
using boost::asio::co_spawn;
using boost::asio::detached;
using boost::asio::use_awaitable;
using boost::asio::ip::tcp;
namespace this_coro = boost::asio::this_coro;
awaitable<void> echo(tcp::socket socket) {
  try {
    char data[1024];
    for (;;) {
      std::size_t n = co_await socket.async_read_some(boost::asio::buffer(data),
                                                      use_awaitable);
      co_await async_write(socket, boost::asio::buffer(data, n), use_awaitable);
    }
  } catch (std::exception &e) {
    std::cerr << "Exception is " << e.what() << '\n';
  }
}
awaitable<void> listener() {

  auto executor = co_await this_coro::executor;
  tcp::acceptor acceptor(executor, {tcp::v4(), 10086});
  for (;;) {
    tcp::socket socket = co_await acceptor.async_accept(use_awaitable);

     co_spawn(executor,echo(std::move(socket)),detached);
  }
}
int main() {
  try {
    boost::asio::io_context ioc(1);

    boost::asio::signal_set signals(ioc, SIGINT, SIGTERM);
    signals.async_wait([&](auto, auto) { ioc.stop(); });
    co_spawn(ioc, listener(), detached);
    ioc.run();

  } catch (std::exception &e) {
    std::cerr << "Exception is " << e.what() << '\n';
  }
  return 0;
}