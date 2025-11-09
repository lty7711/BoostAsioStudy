#include <iostream>
#include <cstdlib>
#include <iostream>
#include <boost/asio.hpp>
#include <set>

const int max_length = 1024;

typedef std::shared_ptr<boost::asio::ip::tcp::socket> socket_ptr;

// 处理单个客户端连接的会话
void session(socket_ptr sock) {
    try {
        std::cout << "Client connected from " << sock->remote_endpoint().address().to_string() 
                  << ":" << sock->remote_endpoint().port() << std::endl;
        
        for (;;) {
            char data[max_length];
            memset(data, '\0', max_length);
            boost::system::error_code error;
            
            // 读取客户端数据
            size_t length = sock->read_some(boost::asio::buffer(data, max_length), error);
            
            if (error == boost::asio::error::eof) {
                std::cout << "Connection closed by client: " 
                          << sock->remote_endpoint().address().to_string() << std::endl;
                break;
            }
            else if (error) {
                throw boost::system::system_error(error);
            }
            
            std::cout << "Received from " << sock->remote_endpoint().address().to_string() 
                      << ": " << data << std::endl;
            
            // 处理消息（这里可以添加你的业务逻辑）
            std::string response = "";
            response += data;
            
            // 发送响应
            boost::asio::write(*sock, boost::asio::buffer(response));  // 将收到的消息返回，这里是使用的string类型
            std::cout << "Sent response: " << response << std::endl;
        }
    }
    catch (std::exception& e) {
        std::cerr << "Exception in session: " << e.what() << std::endl;
    }
    
    std::cout << "Session ended for " << sock->remote_endpoint().address().to_string() << std::endl;
}

void server(boost::asio::io_context& io_context, unsigned short port) {
    // 这里设置了端点
    boost::asio::ip::tcp::acceptor acceptor(io_context, 
        boost::asio::ip::tcp::endpoint(boost::asio::ip::tcp::v4(), port));  // 这里boost::asio::ip::tcp::v4选定了IP地址
    
    std::cout << "Simple server started on port " << port << std::endl;
    
    for (;;) {
        try {
            socket_ptr socket(new boost::asio::ip::tcp::socket(io_context));
            acceptor.accept(*socket);  // 阻塞等待客户端连接
            
            std::cout << "Client connected, processing..." << std::endl;
            session(socket); // 处理完这个客户端才接受下一个，接收并回复用户消息
        }
        catch (std::exception& e) {
            std::cerr << "Error in server: " << e.what() << std::endl;
        }
    }
}

int main(int argc, char* argv[])
{
    try {
        boost::asio::io_context  ioc;  // 创建上下文服务对象
        server(ioc, 10086);  // 启动服务器，监听端口10086
    }
    catch (std::exception& e) {
        std::cerr << "Exception " << e.what() << "\n";
    }
}