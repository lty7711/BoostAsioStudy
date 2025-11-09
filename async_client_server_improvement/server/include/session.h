#pragma once
#include <iostream>
#include <cstdlib>
#include <boost/asio.hpp>
#include <memory>
#include <string>
#include <map>

class Server;

/* 让对象能在成员函数内部安全地获取指向自身的 shared_ptr */
class Session : public std::enable_shared_from_this<Session>{

public:
    Session(boost::asio::io_context& ioc, Server* server);
    ~Session();
    // 这里是不能返回其拷贝的
    boost::asio::ip::tcp::socket& GetSocket();

    void Start();
    std::string GetuUid() {return m_uUid;};
private:
    void CallBackFunRead(std::shared_ptr<Session> newSession, const boost::system::error_code& ec, size_t bytes_transfered);
    void CallBackFunWrite(std::shared_ptr<Session> newSession, const boost::system::error_code& ec, size_t bytes_transfered);
    boost::asio::ip::tcp::socket m_sock;
    std::string m_uUid;  // 每一个Session都可以生成一个唯一的uUid，来进行标记
    Server *m_server;
    enum {MAX_LEN = 1024};
    char m_msg[MAX_LEN];
   
};

class Server{

public:
    Server(boost::asio::io_context& ioc, short port);
    ~Server();
    void EraseSession(std::string uUid);

private:
    void start_accept();
    void handle_accept(std::shared_ptr<Session> newSession, const boost::system::error_code& ec);
    short m_port;
    std::map<std::string, std::shared_ptr<Session>> m_sessionMap;  // 通过Session唯一的uUid来寻找特定的Session
    boost::asio::io_context& m_ioc;
    boost::asio::ip::tcp::acceptor m_acceptor;
    
};