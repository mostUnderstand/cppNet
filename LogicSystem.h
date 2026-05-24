#include <functional>
#include"session.h"
#include"Singleton.h"
#include"LogicNode.h"
#include <map>
#include "const.h"
//注册的回调函数类型
typedef std::function<void(std::shared_ptr<Session>, short msg_id, std::string msg_data)> FunCallBack;

class LogicSystem:public Singleton<LogicSystem>{
    friend class Singleton<LogicSystem>;
    public :
    ~LogicSystem();
    void PostMsgToQue(shared_ptr<LogicNode> msg);
private:
    LogicSystem();
    void DealMsg();
    void RegisterCallBacks();
    void HelloWordCallBack(std::shared_ptr<Session> session, short msg_id, std::string msg_data);
    //工作线程，用来从逻辑队列中取数据并执行回调函数
    std::thread _worker_thread;
    //消息队列
    std::queue<shared_ptr<LogicNode>> _msg_que;
    //互斥锁
    std::mutex _mutex;
    //消费者条件变量，用来控制当逻辑队列为空时保证线程暂时挂起等待，不要干扰其他线程。
    std::condition_variable _consume;
    //表示收到外部的停止信号，逻辑类要中止工作线程并优雅退出
    bool _b_stop;
    std::map<short, FunCallBack> _fun_callbacks;
};