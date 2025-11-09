#include "session.h"
#include <memory>
#include <boost/uuid/uuid_io.hpp>
#include <boost/uuid/uuid_generators.hpp>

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
        std::cout << "read data is " << m_msg << ", length is " << bytes_transfered << std::endl;
        auto self = shared_from_this();  // 保持生命周期
        boost::asio::async_write(m_sock, boost::asio::buffer(m_msg, bytes_transfered), 
                                               std::bind(&Session::CallBackFunWrite, this, self, std::placeholders::_1, std::placeholders::_2));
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
        std::cout << "write data is " << m_msg << ", length is " << bytes_transfered << std::endl;
        memset(m_msg, 0, MAX_LEN);
        auto self = shared_from_this();  // 保持生命周期
        m_sock.async_read_some(boost::asio::buffer(m_msg,  MAX_LEN), std::bind(&Session::CallBackFunRead,
		this, self, std::placeholders::_1, std::placeholders::_2));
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

void Server::start_accept(){
    std::shared_ptr<Session> newSession = std::make_shared<Session>(m_ioc, this);
    // 异步回调整理，accept 也有回调函数，当检测到有读事件发生，就会去调用socket的读写函数
    m_acceptor.async_accept(newSession->GetSocket(), std::bind(&Server::handle_accept, this, newSession, std::placeholders::_1));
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