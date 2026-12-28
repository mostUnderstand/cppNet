#include"server.h"
#include"LogicSystem.h"
int main(){
    boost::asio::io_context ioc;
    LogicSystem::GetInstance();
    //amend 测试
    //优雅退出
    //创建一个信号监听器，绑定到 ioc，并监听 Ctrl+C 和正常终止这两种退出信号
    boost::asio::signal_set signals(ioc,SIGINT,SIGTERM);


    signals.async_wait(
        [&ioc](auto,auto){
            ioc.stop();
        }
    );
    Server server(ioc,10086);
    ioc.run();
    AsioIOServicePool::GetInstance()->stop();
    return 0;
}