#pragma once
#include <iostream>
#include <cstdlib>
#include <boost/asio.hpp>
#include <memory>

class Session{

public:
    Session(boost::asio::io_context& ioc);
    ~Session();
    // 这里是不能返回其拷贝的
    boost::asio::ip::tcp::socket& GetSocket();

    void Start();
private:
    void CallBackFunRead(const boost::system::error_code& ec, size_t bytes_transfered);
    void CallBackFunWrite(const boost::system::error_code& ec);
    boost::asio::ip::tcp::socket m_sock;
    enum {MAX_LEN = 1024};
    char m_msg[MAX_LEN];
};

class Server{

public:
    Server(boost::asio::io_context& ioc, short port);

private:
    void start_accept();
    void handle_accept(Session* new_session, const boost::system::error_code& ec);
    short m_port;
    boost::asio::io_context& m_ioc;
    boost::asio::ip::tcp::acceptor m_acceptor;
    
};
