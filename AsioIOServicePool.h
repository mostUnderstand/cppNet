#include "Singleton.h"
#include <boost/asio/io_context.hpp>
#include <boost/asio/executor_work_guard.hpp>
#include <cstddef>
#include <thread>
#include <vector>
#include <memory>
class AsioIOServicePool:public Singleton<AsioIOServicePool>{
    friend Singleton<AsioIOServicePool>;
    public:
    using IOService=boost::asio::io_context;
    using Work=boost::asio::executor_work_guard<boost::asio::io_context::executor_type>;
    ~AsioIOServicePool();
    AsioIOServicePool(const AsioIOServicePool&)=delete;
    AsioIOServicePool& operator=(const AsioIOServicePool&)=delete;
    //获取IOservice
    IOService& GetIOService();
    void stop();
    private:
    AsioIOServicePool(std::size_t numThreads=std::thread::hardware_concurrency());
    std::vector<std::unique_ptr<Work>> _works;
    std::vector<IOService> _ioServices;
    std::vector<std::thread> _threads;
    std::size_t _nextIOService;
    bool _stopped;
};
