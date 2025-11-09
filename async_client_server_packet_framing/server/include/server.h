#pragma once

#include <map>
#include <memory>
#include <string>
#include <boost/asio.hpp>

class Session;  // 前向声明

class Server{

public:
    Server(boost::asio::io_context& ioc, short port);
    ~Server();
    void EraseSession(std::string uUid);  // 删除指定的Session

private:
    void start_accept();
    void handle_accept(std::shared_ptr<Session> newSession, const boost::system::error_code& ec);
    short m_port;
    std::map<std::string, std::shared_ptr<Session>> m_sessionMap;  // 通过Session唯一的uUid来寻找特定的Session
    boost::asio::io_context& m_ioc;  // 服务端运行上下文
    boost::asio::ip::tcp::acceptor m_acceptor;
    
};