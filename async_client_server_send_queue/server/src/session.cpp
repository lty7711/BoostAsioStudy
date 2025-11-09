#include <boost/uuid/uuid_io.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <thread>
#include <chrono>

#include "server.h"
#include "session.h"

Session::Session(boost::asio::io_context& ioc, Server* server): m_sock(ioc), m_server(server){

    // 生成随机 UUID
    boost::uuids::uuid uuid = boost::uuids::random_generator()();
    m_uUid = boost::uuids::to_string(uuid);
    std::cout << "m_uUid = " << m_uUid << std::endl;
}

Session::~Session(){
    std::cout << m_uUid << " delete Session !!!" << std::endl; 
}

boost::asio::ip::tcp::socket& Session::GetSocket(){
    return m_sock;
}

void Session::Start(){
    memset(m_msg, '\0', MAX_LEN);
    auto self = shared_from_this();  // 保持生命周期
    // 绑定socket的时候，是使用的 async_read_some ，因为无法预测客户端发送数据的大小
    m_sock.async_read_some(boost::asio::buffer(m_msg, MAX_LEN), 
                           std::bind(&Session::CallBackFunRead, this, self, std::placeholders::_1, std::placeholders::_2));
}

void Session::CallBackFunRead(std::shared_ptr<Session> newSession, const boost::system::error_code& ec, size_t bytes_transfered){
    if(!ec){
        std::cout << __FUNCTION__ << " read data is " << m_msg << ", length is " << bytes_transfered << std::endl;
        std::chrono::milliseconds dura(2000);
        std::this_thread::sleep_for(dura);
        SendMsg(m_msg, bytes_transfered);
        // 继续读取数据
        m_sock.async_read_some(boost::asio::buffer(m_msg, MAX_LEN), 
                        std::bind(&Session::CallBackFunRead, this, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
    }
    else{
        // 区分正常断开和真正的错误
        if(ec == boost::asio::error::eof){
            std::cout << "[" << m_uUid << "] Client disconnected normally" << std::endl;
        }
        else if(ec == boost::asio::error::connection_reset){
            std::cout << "[" << m_uUid << "] Client connection reset" << std::endl;
        }
        else{
            std::cout << "[" << m_uUid << "] Read error: " << ec.message() << std::endl;
        }
        m_server->EraseSession(this->m_uUid);
    }
}

void Session::CallBackFunWrite(std::shared_ptr<Session> newSession, const boost::system::error_code& ec, size_t bytes_transfered){
    if (!ec) {
        std::cout << __FUNCTION__ << " write data is " << m_msg << ", length is " << bytes_transfered << std::endl;
        std::shared_ptr<MsgNode> nextMsgNode;

        {
            std::lock_guard<std::mutex> lock(m_msgQueueMtx);
            m_msgQueue.pop();  // 将已经发送完的数据弹出队列
            if(!m_msgQueue.empty()){
                nextMsgNode = m_msgQueue.front(); // 获取队列中的下一个数据
            }
        }  // 锁在这里释放
        
        if(nextMsgNode != nullptr){
            boost::asio::async_write(m_sock, boost::asio::buffer(nextMsgNode->m_dataBuf.get(), nextMsgNode->m_totalLen), 
                                std::bind(&Session::CallBackFunWrite, this, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
        }
    }
    else{
        // 区分正常断开和真正的错误
        if(ec == boost::asio::error::eof){
            std::cout << "[" << m_uUid << "] Client disconnected normally" << std::endl;
        }
        else if(ec == boost::asio::error::connection_reset){
            std::cout << "[" << m_uUid << "] Client connection reset" << std::endl;
        }
        else{
            std::cout << "[" << m_uUid << "] Write error: " << ec.message() << std::endl;
        }
        m_server->EraseSession(this->m_uUid);
    }
}


void Session::SendMsg(const char *dataBuf, size_t dataLen){
    std::shared_ptr<MsgNode> msgToSend;
    
    {
        std::lock_guard<std::mutex> lock(m_msgQueueMtx);
        bool pending = !m_msgQueue.empty();  // 检查是否有未完成的发送数据
        
        m_msgQueue.push(std::make_shared<MsgNode>(dataBuf, dataLen));
        
        if(pending){  // 为true，表示消息队列非空，有未完成的发送操作
            // 直接返回，等待当前发送操作完成后的回调函数处理队列中的
            return;
        }
        
        // 拷贝 shared_ptr，增加引用计数
        msgToSend = m_msgQueue.front();
    } // 锁在这里释放
    
    // 在锁外使用拷贝的 shared_ptr
    boost::asio::async_write(m_sock,
        boost::asio::buffer(msgToSend->m_dataBuf.get(), msgToSend->m_totalLen), 
        std::bind(&Session::CallBackFunWrite, this, shared_from_this(), 
                  std::placeholders::_1, std::placeholders::_2));
}