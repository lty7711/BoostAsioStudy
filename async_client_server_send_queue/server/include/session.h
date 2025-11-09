#pragma once
#include <iostream>
#include <cstdlib>
#include <boost/asio.hpp>
#include <memory>
#include <string>
#include <queue>
#include <mutex>

class Server;  // 前向声明

class MsgNode{

    friend class Session;
public:
    MsgNode(const char *dataBuf, size_t totalLen): m_totalLen(totalLen){
       m_dataBuf = std::shared_ptr<char>(new char[totalLen], std::default_delete<char[]>());
        memset(m_dataBuf.get(), '\0', totalLen);
        memcpy(m_dataBuf.get(), dataBuf, totalLen);
    }

    ~MsgNode(){

    }
private:
    size_t m_curLen;  // 表示当前已经接受或者已经发送的数据长度
    size_t m_totalLen; // 表示总的数据长度
    std::shared_ptr<char> m_dataBuf;  // 数据缓冲区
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
    void SendMsg(const char *dataBuf, size_t dataLen);  // 发送消息接口

private:
    void CallBackFunRead(std::shared_ptr<Session> newSession, const boost::system::error_code& ec, size_t bytes_transfered);
    void CallBackFunWrite(std::shared_ptr<Session> newSession, const boost::system::error_code& ec, size_t bytes_transfered);
    boost::asio::ip::tcp::socket m_sock;
    std::string m_uUid;  // 每一个Session都可以生成一个唯一的uUid，来进行标记
    Server *m_server; // 持有Server的指针，方便在析构时通知Server删除自己
    enum {MAX_LEN = 1024};
    char m_msg[MAX_LEN];
    
    // 消息队列
    std::queue<std::shared_ptr<MsgNode>> m_msgQueue;  // 消息队列
    std::mutex m_msgQueueMtx;  // 互斥锁，保护消息队列的线程安全
};

