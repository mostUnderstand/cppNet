#pragma once
#include "session.h"
#include "MsgNode.h"
#include <memory>
class LogicNode {
    friend class LogicSystem;
public:
    LogicNode(std::shared_ptr<Session>, std::shared_ptr<RecvNode>);
private:
    std::shared_ptr<Session> _session;
    std::shared_ptr<RecvNode> _recvnode;
};