#include "session.h"

Session::Session(boost::asio::io_context& ioc): m_sock(ioc){}

Session::~Session(){
    std::cout << "delete Session !!!" << std::endl; 
}

boost::asio::ip::tcp::socket& Session::GetSocket(){
    return m_sock;
}

void Session::Start(){
    memset(m_msg, '\0', MAX_LEN);
    m_sock.async_read_some(boost::asio::buffer(m_msg, MAX_LEN), 
                           std::bind(&Session::CallBackFunRead, this, std::placeholders::_1, std::placeholders::_2));
    // boost::asio::async_read(m_sock, boost::asio::buffer(m_msg, MAX_LEN), 
    //                        std::bind(&Session::CallBackFunRead, this, std::placeholders::_1, std::placeholders::_2));
}

void Session::CallBackFunRead(const boost::system::error_code& ec, size_t bytes_transfered){
    if(!ec){
        std::cout << "read data is " << m_msg << ", length is " << bytes_transfered << std::endl;
        boost::asio::async_write(m_sock, boost::asio::buffer(m_msg, bytes_transfered), 
                                               std::bind(&Session::CallBackFunWrite, this, std::placeholders::_1));
    }
    else{
        delete this;
    }
}

void Session::CallBackFunWrite(const boost::system::error_code& ec){
    if (!ec) {
	memset(m_msg, 0, MAX_LEN);
	m_sock.async_read_some(boost::asio::buffer(m_msg,  MAX_LEN), std::bind(&Session::CallBackFunRead,
		this, std::placeholders::_1, std::placeholders::_2));

//    boost::asio::async_read(m_sock, boost::asio::buffer(m_msg,  MAX_LEN), std::bind(&Session::CallBackFunRead,
// 		this, std::placeholders::_1, std::placeholders::_2));
    }
    else{
        delete this;
    }
}

Server::Server(boost::asio::io_context& ioc, short port): 
        m_ioc(ioc), 
        m_port(port), 
        m_acceptor(ioc, boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port)){
    
    start_accept();
}

void Server::start_accept(){
    Session* new_session = new Session(m_ioc);
    // 异步回调整理，accept 也有回调函数，当检测到有读事件发生，就会去调用socket的读写函数
    m_acceptor.async_accept(new_session->GetSocket(), std::bind(&Server::handle_accept, this, new_session, std::placeholders::_1));
}

// accept的回调函数
void Server::handle_accept(Session* new_session, const boost::system::error_code& ec){
    if (!ec) {
        new_session->Start();
    }
    else {
        delete new_session;
    }

    start_accept(); // 注意这里完成一次接受后，还需要再次注册socket
}