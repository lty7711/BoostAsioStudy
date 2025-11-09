#pragma once
#include <iostream>
#include <cstdlib>
#include <boost/asio.hpp>
#include <memory>
#include <string>
#include <queue>
#include <mutex>

class Server;  // 前向声明
class LogicalSystem;

#define MAX_LEN 1024*2
#define HEADER_TOTAL_LEN        4       // 定义包头的长度为4个字节
#define HEADER_ID_LEN           2       // 头部id占用字节数
#define HEADER_DATA_LEN         2       // 头部包体长度占用字节数

inline const uint16_t MAX_SENDQUE = 1000;  // 发送队列的最大长度

class MsgNode{
    friend class Session;
public:
    /*
        totalLen: 包体长度
    */
    MsgNode(uint16_t totalLen):m_totalLen(totalLen), m_curLen(0){
        m_dataBuf = std::shared_ptr<char>(new char[totalLen + 1], std::default_delete<char[]>());
        memset(m_dataBuf.get(), 0, totalLen + 1);
    }

    virtual ~MsgNode(){

    }

    void Clear(){
        m_curLen = 0;   
        memset(m_dataBuf.get(), 0, m_totalLen + 1);
    }

    uint16_t m_curLen;  // 表示当前已经接受或者已经发送的数据长度
    uint16_t m_totalLen; // 有效数据数据内容长度
    std::shared_ptr<char> m_dataBuf;  // 数据缓冲区
};

class RecvNode : public MsgNode{
    friend class Session;
    friend class LogicalSystem;
public:
    /*
        totalLen: 包体长度
        msgId: 消息ID
    */
    RecvNode(uint16_t totalLen, uint16_t msgId);

    ~RecvNode(){};

private:
    uint16_t m_msgId;
};

class SendNode : public MsgNode{
    friend class LogicalSystem;
public:
    /*
        msg：包体数据
        totalLen: 包体长度
        msgId: 消息Id
    */
    SendNode(const char* msg, uint16_t totalLen, uint16_t msgId);

    ~SendNode(){};

private:
    uint16_t m_msgId;
};

/* 让对象能在成员函数内部安全地获取指向自身的 shared_ptr */
class Session : public std::enable_shared_from_this<Session>{

public:
    Session(boost::asio::io_context& ioc, Server* server);
    ~Session();
    // 这里是不能返回其拷贝的
    boost::asio::ip::tcp::socket& GetSocket();
    void Start();
    std::string GetuUid() {return m_uUid;};
    void SendMsg(const char *dataBuf, uint16_t dataLen, uint16_t msgId);  // 发送消息接口
    void SendMsg(const std::string& dataBuf, uint16_t msgId);
private:
    void CallBackFunRead(std::shared_ptr<Session> newSession, const boost::system::error_code& ec, size_t bytes_transfered);
    void CallBackFunWrite(std::shared_ptr<Session> newSession, const boost::system::error_code& ec, size_t bytes_transfered);
    void HandleTcpPacket(size_t bytes_transfered);
    void CloseSock();
    boost::asio::ip::tcp::socket m_sock;
    std::string m_uUid;  // 每一个Session都可以生成一个唯一的uUid，来进行标记
    Server *m_server; // 持有Server的指针，方便在析构时通知Server删除自己
    char m_msg[MAX_LEN];
    
    // 消息队列
    std::queue<std::shared_ptr<MsgNode>> m_msgQueue;  // 消息队列
    std::mutex m_msgQueueMtx;  // 互斥锁，保护消息队列的线程安全

    // 粘包处理数据结构
    enum ReadState {READ_HEADER, READ_BODY};
    ReadState m_readState; // 当前读取状态，初始为读取包头
    std::shared_ptr<MsgNode> m_msgHeader; // 用于存储包头的MsgNode
    std::shared_ptr<MsgNode> m_msgBody; // 用于存储包体的MsgNode

};

