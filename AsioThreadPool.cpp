#include "AsioThreadPool.h"

AsioThreadPool::AsioThreadPool(int thread_num)
    : _work(std::make_unique<boost::asio::executor_work_guard<boost::asio::io_context::executor_type>>(
          _ioc.get_executor())) {
    for (int i = 0; i < thread_num; ++i) {
        _threads.emplace_back([this]() {
            _ioc.run();
        });
    }
}

AsioThreadPool::~AsioThreadPool() {
    stop();
}

boost::asio::io_context& AsioThreadPool::getIOContext() {
    return _ioc;
}

void AsioThreadPool::stop() {
    _work.reset();
    for (auto& t : _threads) {
        if (t.joinable()) {
            t.join();
        }
    }
}
