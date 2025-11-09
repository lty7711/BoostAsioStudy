#include "server.h"
#include "session.h"
#include <iostream>

Server::Server(boost::asio::io_context& ioc, short port): 
        m_ioc(ioc), 
        m_port(port), 
        m_acceptor(ioc, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port)){
    
    start_accept();
}

Server::~Server(){
    m_sessionMap.clear();
    std::cout << "Server close, all sessions clear !!!" << std::endl;
}

// 每一个Session对应一个客户端连接
void Server::start_accept(){
    std::shared_ptr<Session> newSession = std::make_shared<Session>(m_ioc, this);
    // 异步回调整理，accept 也有回调函数，当检测到有读事件发生，就会去调用socket的读写函数
    m_acceptor.async_accept(newSession->GetSocket(), std::bind(&Server::handle_accept, this, newSession, std::placeholders::_1));
    std::cout << "Server is listening on port " << m_port << " ..." << std::endl;
}

// accept的回调函数
void Server::handle_accept(std::shared_ptr<Session> newSession, const boost::system::error_code& ec){
    if (!ec) {
        newSession->Start();
        m_sessionMap.insert({newSession->GetuUid(), newSession});
        std::cout << "New connection accepted. Total sessions: " << m_sessionMap.size() << std::endl;
    }
    else{
        m_sessionMap.clear();  // 若不能开始监听，就全部删除
    }

    start_accept(); // 注意这里完成一次接受后，还需要再次注册socket
}

void Server::EraseSession(std::string uUid){
    m_sessionMap.erase(uUid);
}