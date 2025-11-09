#include <boost/uuid/uuid_io.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <thread>
#include <chrono>
#include "server.h"
#include "session.h"
#include "logical_system.h"

RecvNode::RecvNode(uint16_t totalLen, uint16_t msgId): MsgNode(totalLen), m_msgId(msgId){

}

SendNode::SendNode(const char* msg, uint16_t totalLen, uint16_t msgId):MsgNode(totalLen + HEADER_TOTAL_LEN), m_msgId(msgId){
    // 将消息ID从主机序转换为网络序
    uint16_t msgId_host_to_net = boost::asio::detail::socket_ops::host_to_network_short(msgId);
    // 将消息长度从主机序转换为网络序
    uint16_t totalLen_host_to_net = boost::asio::detail::socket_ops::host_to_network_short(totalLen);
    
    // copy消息ID 
    memcpy(m_dataBuf.get() + m_curLen, &msgId_host_to_net, HEADER_ID_LEN);
    m_curLen += HEADER_ID_LEN;
    // copy数据长度
    memcpy(m_dataBuf.get() + m_curLen, &totalLen_host_to_net, HEADER_DATA_LEN);
    m_curLen += HEADER_DATA_LEN;
    // copy数据
    memcpy(m_dataBuf.get() + m_curLen, msg, totalLen);
    m_curLen += totalLen;
}


Session::Session(boost::asio::io_context& ioc, Server* server): 
                m_sock(ioc), m_server(server), 
                m_readState(READ_HEADER), m_msgBody(nullptr){

    // 生成随机 UUID
    boost::uuids::uuid uuid = boost::uuids::random_generator()();
    m_uUid = boost::uuids::to_string(uuid);
    std::cout << "m_uUid = " << m_uUid << std::endl;
    memset(m_msg, 0, MAX_LEN);
    m_msgHeader = std::make_shared<MsgNode>(HEADER_TOTAL_LEN);
    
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
        // 拷贝数据
        std::string data_copy(m_msg, bytes_transfered);

        /* 注释代码可用于粘包测试 */
        // ✅ 打印可打印字符版本
        // std::cout << __FUNCTION__ << " read " << bytes_transfered << " bytes: [";
        // for(size_t i = 0; i < bytes_transfered; ++i){
        //     if(isprint((unsigned char)m_msg[i])){
        //         std::cout << m_msg[i];
        //     } else {
        //         printf("\\x%02X", (unsigned char)m_msg[i]);
        //     }
        // }
        // std::cout << "]" << std::endl;
        // std::chrono::milliseconds dura(2000);
        // std::this_thread::sleep_for(dura);

        HandleTcpPacket(bytes_transfered);  // 处理粘包问题
        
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
        CloseSock();
        m_server->EraseSession(this->m_uUid);
    }
}

void Session::CallBackFunWrite(std::shared_ptr<Session> newSession, const boost::system::error_code& ec, size_t bytes_transfered){
    if (!ec) {
        std::cout << __FUNCTION__ << " Write data length is " << bytes_transfered << std::endl;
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
        CloseSock();
        m_server->EraseSession(this->m_uUid);
    }
}


void Session::SendMsg(const char *dataBuf, uint16_t dataLen, uint16_t msgId){
    std::shared_ptr<MsgNode> msgToSend;
    // std::cout << "Send Queue size is " << m_msgQueue.size() << std::endl;
    int send_que_size = m_msgQueue.size();
    if (send_que_size > MAX_SENDQUE) {
        std::cout << "session: " << m_uUid << " send que fulled, size is " << MAX_SENDQUE << std::endl;
        return;
    }

    {
        std::lock_guard<std::mutex> lock(m_msgQueueMtx);
        bool pending = !m_msgQueue.empty();  // 检查是否有未完成的发送数据
        
        m_msgQueue.push(std::make_shared<SendNode>(dataBuf, dataLen, msgId));
        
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

void Session::SendMsg(const std::string& dataBuf, uint16_t msgId){
    SendMsg(dataBuf.c_str(), dataBuf.size(), msgId);
}

void Session::CloseSock(){
    m_sock.close();  // 关闭socket
}

void Session::HandleTcpPacket(size_t bytes_transfered){
    /*
        分为四种情况
        
        处理包头状态：
            处理完包头，没有剩余字节：
            处理完包头，有剩余字节：
                剩余字节不满足包体长度
                剩余字节满足包体长度
        
        处理包体状态：
            接收到的字节满足包体长度
            接收到的字节不满足包体长度

    */
   int copy_len = 0; // 当前已经处理的字节个数
   
    while(bytes_transfered > 0){
        // 处理包头状态
        if(m_readState == READ_HEADER){
            // 当前接收到的字节数 加上 已经处理的包头字节数 小于 指定包头长度
            if(bytes_transfered + m_msgHeader->m_curLen < HEADER_TOTAL_LEN){
                memcpy(m_msgHeader->m_dataBuf.get() + m_msgHeader->m_curLen, m_msg + copy_len, bytes_transfered);
                m_msgHeader->m_curLen += bytes_transfered;
                // bytes_transfered = 0;  // 没有未处理的字节
                memset(m_msg, '\0', MAX_LEN);
                // 绑定下一次读取
                m_sock.async_read_some(boost::asio::buffer(m_msg, MAX_LEN), 
                        std::bind(&Session::CallBackFunRead, this, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
                return;
            }
            else{ // 当前接收到的字节数 加上 已经处理的包头字节数 大于或等于 指定包头长度

                memcpy(m_msgHeader->m_dataBuf.get() + m_msgHeader->m_curLen, m_msg + copy_len, HEADER_TOTAL_LEN - m_msgHeader->m_curLen);
                copy_len += HEADER_TOTAL_LEN - m_msgHeader->m_curLen;  // 已经处理的字节个数
                bytes_transfered -= (HEADER_TOTAL_LEN - m_msgHeader->m_curLen); // 剩余未处理的字节数
                m_msgHeader->m_curLen = HEADER_TOTAL_LEN;
                
                // 获取消息ID
                uint16_t msgId = 0; // 消息ID
                memcpy(&msgId, m_msgHeader->m_dataBuf.get(), HEADER_ID_LEN);
                // 将网络序转换为主机序
                msgId = boost::asio::detail::socket_ops::network_to_host_short(msgId);

                // 获取包体长度
                uint16_t body_len = 0;
                memcpy(&body_len, m_msgHeader->m_dataBuf.get() + HEADER_ID_LEN , HEADER_DATA_LEN);
                // 将网络序转换为主机序
                body_len = boost::asio::detail::socket_ops::network_to_host_short(body_len);

                if(body_len <= 0 || body_len > MAX_LEN){
                    std::cout << "invalid data body length is " << body_len << std::endl;
                    m_msgBody.reset();
                    m_msgHeader.reset();
                    CloseSock();
                    m_server->EraseSession(m_uUid);  // 闭包延长生命周期使用的
                    return;
                }
                m_msgBody = std::make_shared<RecvNode>(body_len, msgId);  // 初始化 包体

                if(bytes_transfered < body_len){  // 剩余未处理字节数 小于 需要的包体长度
                    memcpy(m_msgBody->m_dataBuf.get() + m_msgBody->m_curLen, m_msg + copy_len, bytes_transfered);
                    m_msgBody->m_curLen += bytes_transfered;
                    // bytes_transfered = 0;  // 没有未处理的字节
                    memset(m_msg, '\0', MAX_LEN);

                    m_sock.async_read_some(boost::asio::buffer(m_msg, MAX_LEN), 
                        std::bind(&Session::CallBackFunRead, this, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
                    
                    m_readState = READ_BODY; // 转换为处理 body 状态
                    return;
                }
                else{  // 剩余未处理字节数 加上包体已有长度 大于等于 需要的包体长度
                    memcpy(m_msgBody->m_dataBuf.get() + m_msgBody->m_curLen , m_msg + copy_len, body_len);
                    bytes_transfered -= body_len; // 剩余未处理的字节数
                    copy_len += body_len;
                    std::cout << "msgId is " << (dynamic_cast<RecvNode*>(m_msgBody.get()))->m_msgId << ", ";
                    std::cout << "Complete packet received: " 
                        << std::string(m_msgBody->m_dataBuf.get(), m_msgBody->m_totalLen) << std::endl;
                    // SendMsg(m_msgBody->m_dataBuf.get(), m_msgBody->m_totalLen, (dynamic_cast<RecvNode*>(m_msgBody.get()))->m_msgId);
                    LogicalSystem::GetInstance()->PushMsgToQue(std::make_shared<LogicalNode>(shared_from_this(), std::static_pointer_cast<RecvNode>(m_msgBody)));
                    m_readState = READ_HEADER; // 转换为处理 header 状态
                    m_msgHeader->Clear();  // 清除包头数据
                }
            }
        }
        else{  // 直接进入处理 包体 状态
            if(bytes_transfered + m_msgBody->m_curLen < m_msgBody->m_totalLen){  // 接收到的字节数和已有包体长度 小于 所需包体长度
                memcpy(m_msgBody->m_dataBuf.get() + m_msgBody->m_curLen, m_msg + copy_len, bytes_transfered);
                m_msgBody->m_curLen += bytes_transfered;
                // bytes_transfered = 0;  // 没有未处理的字节
                memset(m_msg, '\0', MAX_LEN);

                m_sock.async_read_some(boost::asio::buffer(m_msg, MAX_LEN), 
                    std::bind(&Session::CallBackFunRead, this, shared_from_this(), std::placeholders::_1, std::placeholders::_2));
                
                return;
            }
            else{ // 接收到的字节数和已有包体长度 大于等于 所需包体长度
                memcpy(m_msgBody->m_dataBuf.get() + m_msgBody->m_curLen , m_msg + copy_len, m_msgBody->m_totalLen-m_msgBody->m_curLen);
                bytes_transfered -= (m_msgBody->m_totalLen-m_msgBody->m_curLen); // 剩余未处理的字节数
                copy_len += m_msgBody->m_totalLen-m_msgBody->m_curLen; // 已经处理的字节数

                std::cout << "msgId is " << (dynamic_cast<RecvNode*>(m_msgBody.get()))->m_msgId << ", ";
                std::cout << "Complete packet received: " 
                        << std::string(m_msgBody->m_dataBuf.get(), m_msgBody->m_totalLen) << " " << m_msgBody->m_totalLen << std::endl;
                // SendMsg(m_msgBody->m_dataBuf.get(), m_msgBody->m_totalLen, (dynamic_cast<RecvNode*>(m_msgBody.get()))->m_msgId);
                LogicalSystem::GetInstance()->PushMsgToQue(std::make_shared<LogicalNode>(shared_from_this(), std::static_pointer_cast<RecvNode>(m_msgBody)));
                m_readState = READ_HEADER; // 转换为处理 header 状态
                m_msgHeader->Clear();  // 清除包头数据
            }

        }
    }

    // 处理完所有数据后，继续异步读取
    memset(m_msg, '\0', MAX_LEN);
    m_sock.async_read_some(boost::asio::buffer(m_msg, MAX_LEN), 
        std::bind(&Session::CallBackFunRead, this, shared_from_this(), 
                  std::placeholders::_1, std::placeholders::_2));
}