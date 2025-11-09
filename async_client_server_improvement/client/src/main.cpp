#include <iostream>
#include <boost/asio.hpp>
const int MAX_LENGTH = 1024;

/**
 * boost asio 提供如下读写函数
 * 读函数 read_some()  read()  receive() read_until()
 * 写函数 write_some() write() write_until() send() send_to()
 * 
 * read用法
 * boost::asio::io_context ioc;
 * const int MAX_LENGTH = 1024;
 * char buf[MAX_LENGTH];
 * boost::asio::ip::tcp::socket sock(ioc);
 * size_t reply_length = boost::asio::read(sock, boost::asio::buffer(reply, MAX_LENGTH));  // 一次性读取指定长度的数据，若读取数据小于指定长度，则阻塞等待
 * 
 * read_some用法
 * boost::asio::io_context ioc;
 * const int MAX_LENGTH = 1024;
 * char buf[MAX_LENGTH];
 * int total_read_length = 0;  // 当前已经读取的数据长度
 * boost::asio::ip::tcp::socket sock(ioc);
 * while(total_read_length < MAX_LENGTH){
 *   total_read_length += sock.read_some(boost::asio::buffer(buf + total_read_length, MAX_LENGTH - total_read_length));
 * }  // 循环读取数据，直到读取到指定长度的数据，若每次读取数据小于指定长度，则继续读取
 * 
 * receive()用法
 * boost::asio::io_context ioc;
 * const int MAX_LENGTH = 1024;
 * char buf[MAX_LENGTH];
 * boost::asio::ip::tcp::socket sock(ioc);
 * size_t reply_length = sock.receive(boost::asio::buffer(buf, MAX_LENGTH));  // 读取到数据可能小于指定长度的数据
 * 
 * read_until()用法
 * boost::asio::io_context ioc;
 * const int MAX_LENGTH = 1024;
 * char buf[MAX_LENGTH];
 * boost::asio::ip::tcp::socket sock(ioc);
 * boost::asio::streambuf buf;
 * size_t reply_length = boost::asio::read_until(sock, buf, "1");  // 读取直到遇到'1'
 * 
 * 写函数 write_some() write() write_until() send() send_to()
 * 
 * write_some()用法
 * boost::asio::io_context ioc;
 * const int MAX_LENGTH = 1024;
 * char buf[MAX_LENGTH];
 * boost::asio::ip::tcp::socket sock(ioc);
 * size_t real_write_length = 0;  // 当前已经写入的数据长度
 * while(real_write_length < MAX_LENGTH){
 *   real_write_length += sock.write_some(boost::asio::buffer(buf + real_write_length, MAX_LENGTH - real_write_length));
 * }  // 循环写数据，直到写入指定长度的数据，若每次写入数据小于指定长度，则继续写
 * 
 * write()用法
 * boost::asio::io_context ioc;
 * const int MAX_LENGTH = 1024;
 * char buf[MAX_LENGTH];
 * boost::asio::ip::tcp::socket sock(ioc);
 * size_t write_length = boost::asio::write(sock, boost::asio::buffer(buf, MAX_LENGTH));  // 一次性写入指定长度的数据，若写入数据小于指定长度，则阻塞等待,直到全部写入完成
 * 
 * send()用法
 * boost::asio::io_context ioc;
 * const int MAX_LENGTH = 1024;
 * char buf[MAX_LENGTH];
 * boost::asio::ip::tcp::socket sock(ioc);
 * size_t write_length = sock.send(boost::asio::buffer(buf, MAX_LENGTH));  // 实际写入的数据长度可能小于指定长度
 */

 
int main(){
    try{
        // 创建上下文服务对象
        boost::asio::io_context ioc;
        // 创建远程客户端地址
        boost::asio::ip::tcp::endpoint remote_ep = boost::asio::ip::tcp::endpoint(boost::asio::ip::make_address("127.0.0.1"), 10086);

        std::cout << "**** Client: \n"<< "IP: " << remote_ep.address().to_string() << ", Port: " << remote_ep.port() << std::endl;
        boost::asio::ip::tcp::socket sock(ioc);  // 创建socket

        boost::system::error_code error = boost::asio::error::host_not_found;

        sock.connect(remote_ep, error);  // 连接服务器  这里连接时，客户端自动分配地址和端口
        if (error) {
            std::cout << "connect failed, code is " << error.value() << " error msg is " << error.message();
            return 0;
        }
        std::cout << "Enter message: ";
        char request[MAX_LENGTH];
        std::cin.getline(request, MAX_LENGTH);  // 获取用户输入

        size_t request_length = strlen(request);
        boost::asio::write(sock, boost::asio::buffer(request, request_length));  // 一次性发送数据，直到发送成功

        char reply[MAX_LENGTH];

        /******  read_until 测试 **********/
        // boost::asio::streambuf buf;
        // size_t reply_length = boost::asio::read_until(sock, buf, "1");  // 读取直到遇到'1'
        // if (reply_length <= 0) {
        //     std::cout << "read_until failed" << std::endl;
        // }
        // // 将buf内容读取到reply中
        // std::istream is(&buf);
        // is.read(reply, reply_length);

        /******  receive 测试 **********/
        // int reply_length =  sock.receive(boost::asio::buffer(reply, MAX_LENGTH));
        // if (reply_length <= 0) {
        //     std::cout << "receive failed" << std::endl;
        // }

        /****** read_some 测试 **********/
        size_t reply_length = 0;  // 当前已经读取的数据长度
        while(reply_length < request_length){
            reply_length += sock.read_some(boost::asio::buffer(reply + reply_length, request_length - reply_length), error);
        }  // 循环读取数据，直到读取到指定长度的数据，若每次读取数据小于指定长度，则继续读取

        /****** read 测试 **********/
        // size_t reply_length = boost::asio::read(sock,boost::asio::buffer(reply, request_length+1));  // 必须接受指定长度数据，否则会一直阻塞
        
        if (error == boost::asio::error::eof) { 
            std::cout << "Connection closed by server\n";
            return 0;
        }
        else if (error) {
            throw boost::system::system_error(error); // Some other error.
        }
        
        std::cout << "Reply is: ";
        std::cout.write(reply, reply_length);
        std::cout << "\n";
        system("pause");
    }
    catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }
    

    return 0;
}