#include "logical_system.h"
#include "const.h"

LogicalNode::LogicalNode(std::shared_ptr<Session> session, std::shared_ptr<RecvNode> recvNode) :
                        m_session(session),  m_recvNode(recvNode){
    
    std::cout << __FUNCTION__ << " " << m_recvNode->m_totalLen << std::endl;


}

LogicalNode::~LogicalNode(){

}

LogicalSystem::LogicalSystem(): m_bStop(false){
    RegisterCallBacks();
    m_workerThread = std::thread(&LogicalSystem::DealMsg, this);
}

LogicalSystem::~LogicalSystem(){
    m_bStop = true;
    m_cv.notify_one();
    if(m_workerThread.joinable()){
        m_workerThread.join();
    }
}

// 存放待回复的消息
void LogicalSystem::PushMsgToQue(std::shared_ptr<LogicalNode> msgNode){
    // 支持手动解锁和上锁 lock_guard 不支持，配合条件变量的时候需要使用这个
    std::unique_lock<std::mutex> lock(m_mtx);
    m_msgQue.push(msgNode);
    // std::cout << __FUNCTION__ << msgNode->m_recvNode->m_totalLen << " " << msgNode->m_recvNode->m_dataBuf.get() << std::endl;
    if(m_msgQue.size() == 1){
        m_cv.notify_one();  // 通知等待线程
    }
}

void LogicalSystem::DealMsg(){
    for(;;){
        std::unique_lock<std::mutex> unique_lk(m_mtx);
        // 如果队列为空或者停止
        while(m_msgQue.empty() && !m_bStop){
            m_cv.wait(unique_lk);  // 条件变量等待
        }
        
        // 如果为true，表示结束发送，但要把发送队列内容，发送完成
        if(m_bStop){
            // 当队列不为空
            while(!m_msgQue.empty()){
                auto msgNode = m_msgQue.front();  // 取数据
                auto msgFunCallBackIter = m_funCallbackMap.find(msgNode->m_recvNode->m_msgId);  // 根据消息ID查找处理函数
                if(msgFunCallBackIter == m_funCallbackMap.end()){  // 没找到消息处理函数
                    m_msgQue.pop();
                    continue;
                }
                msgFunCallBackIter->second(msgNode->m_session, msgNode->m_recvNode->m_msgId,  
                                           std::string(msgNode->m_recvNode->m_dataBuf.get(), 
                                           msgNode->m_recvNode->m_totalLen));
                m_msgQue.pop();  // 弹出数据
                // msgNode->m_session->SendMsg()
            }
            break;
        }

        auto msgNode = m_msgQue.front();  // 取数据
        auto msgFunCallBackIter = m_funCallbackMap.find(msgNode->m_recvNode->m_msgId);  // 根据消息ID查找处理函数
        if(msgFunCallBackIter == m_funCallbackMap.end()){  // 没找到消息处理函数
            m_msgQue.pop();
            continue;
        }
        msgFunCallBackIter->second(msgNode->m_session, msgNode->m_recvNode->m_msgId,  
                                    std::string(msgNode->m_recvNode->m_dataBuf.get(), 
                                    msgNode->m_recvNode->m_totalLen));
        m_msgQue.pop();  // 弹出数据
    }
}

void LogicalSystem::RegisterCallBacks(){
    m_funCallbackMap[MSG_ID] = [this](std::shared_ptr<Session> session, uint16_t msg_id, std::string msg_data){
        HelloWordCallBack(session, msg_id, msg_data);
    };
}

void LogicalSystem::HelloWordCallBack(std::shared_ptr<Session> session, uint16_t msg_id, std::string msg_data){
    
    session->SendMsg(msg_data,msg_id);
}