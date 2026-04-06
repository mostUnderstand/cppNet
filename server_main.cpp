#include"server.h"
int main(){
    boost::asio::io_context ioc;
    Server server(ioc,10086);
    ioc.run();
    return 0;
}