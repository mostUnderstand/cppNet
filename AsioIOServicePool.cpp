#include "AsioIOServicePool.h"

AsioIOServicePool::AsioIOServicePool(std::size_t numThreads):_works(numThreads),_ioServices(numThreads),_nextIOService(0),_stopped(false){
    //创建Work
    for(std::size_t i=0;i<numThreads;++i){
        _works[i] = std::make_unique<Work>(_ioServices[i].get_executor());
    }
    
    //创建IOservice线程
    for(std::size_t i=0;i<numThreads;++i){
        _threads.emplace_back([this,i](){
            _ioServices[i].run();
        });
    }

}
boost::asio::io_context& AsioIOServicePool::GetIOService() {
    auto& service = _ioServices[_nextIOService];
    _nextIOService = (_nextIOService + 1) % _ioServices.size();
    return service;
}
void AsioIOServicePool::stop(){
    if(_stopped){
        return;
    }
    _stopped = true;
    for(auto& work : _works){
        if(work){
            work->reset();
        }
    }
    for(auto& thread : _threads){
        if(thread.joinable()){
            thread.join();
        }
    }
}
AsioIOServicePool::~AsioIOServicePool(){
    stop();
}