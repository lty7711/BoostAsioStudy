#pragma once

#include <queue>
#include <thread>
#include <map>

#include "session.h"
#include "singleton.h"


class LogicalNode {

    friend class LogicalSystem;
public:
    LogicalNode(std::shared_ptr<Session> session, std::shared_ptr<RecvNode>);
    ~LogicalNode();

private:
    std::shared_ptr<Session> m_session;
    std::shared_ptr<RecvNode> m_recvNode;

};

typedef std::function<void(std::shared_ptr<Session>, uint16_t msg_id, std::string msg_data)> FunCallBack;
class LogicalSystem : public Singleton<LogicalSystem>{

    friend class Singleton<LogicalSystem>;
public:
    ~LogicalSystem();
    void PushMsgToQue(std::shared_ptr<LogicalNode> msgNode); // 存放待回复的消息

private:
    LogicalSystem();  // 构造函数，私有化
    void DealMsg();  // 处理消息 
    void RegisterCallBacks();
    void HelloWordCallBack(std::shared_ptr<Session> session, uint16_t msg_id, std::string msg_data);
    std::thread m_workerThread;
    std::queue<std::shared_ptr<LogicalNode>> m_msgQue;
    std::mutex m_mtx;
    std::condition_variable m_cv;
    bool m_bStop;
    std::map<uint16_t, FunCallBack> m_funCallbackMap;

};