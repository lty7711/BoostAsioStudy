#include <iostream>
#include <boost/asio.hpp>
#include <thread>

const int MAX_LENGTH = 1024 * 2;
const int HEADER_ID_LEN = 2;
const int HEADER_DATA_LEN = 2;
const int HEADER_TOTAL_LEN = 4;

 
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

        std::thread send_thread([&sock] {
            for (;;) {
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
                const char* request = "hello world!";
                uint16_t request_length = strlen(request);
                uint16_t request_id = 1001;
                char send_data[MAX_LENGTH] = { 0 };
                // 将主机序转换为网络序
                uint16_t request_length_host_to_net = boost::asio::detail::socket_ops::host_to_network_short(request_length);
                uint16_t request_id_host_to_net = boost::asio::detail::socket_ops::host_to_network_short(request_id);
                memcpy(send_data, &request_id_host_to_net, 2);
                memcpy(send_data+2, &request_length_host_to_net, 2);
                memcpy(send_data + HEADER_TOTAL_LEN, request, request_length);
                boost::asio::write(sock, boost::asio::buffer(send_data, request_length + HEADER_TOTAL_LEN));
            }
        });

        std::thread recv_thread([&sock] {
            for (;;) {
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
                std::cout << "begin to receive..." << std::endl;
                char reply_head_id[HEADER_ID_LEN];
                uint16_t reply_length = boost::asio::read(sock, boost::asio::buffer(reply_head_id, HEADER_ID_LEN));
                uint16_t msgId = 0;
                memcpy(&msgId, reply_head_id, HEADER_ID_LEN);
                msgId = boost::asio::detail::socket_ops::network_to_host_short(msgId);
                std::cout << "msgId is " << msgId << ", ";

                char reply_len[HEADER_DATA_LEN];
                reply_length = boost::asio::read(sock, boost::asio::buffer(reply_len, HEADER_DATA_LEN));
                uint16_t msglen = 0;
                memcpy(&msglen, reply_len, HEADER_DATA_LEN);
                // 将网络序转换为主机序
                msglen = boost::asio::detail::socket_ops::network_to_host_short(msglen);
                std::cout << "msgLen is " << msglen << ", ";

                char msg[MAX_LENGTH] = { 0 };
                uint16_t  msg_length = boost::asio::read(sock, boost::asio::buffer(msg, msglen));
                std::cout << "Reply is: ";
                std::cout.write(msg, msglen) << std::endl;
                // std::cout << "Reply len is " << msglen;
                std::cout << "\n";
            }
            });
        send_thread.join();
        recv_thread.join();

        // std::cout << "Enter message: ";
        // char body[MAX_LENGTH];
        
        // memset(body, 0, MAX_LENGTH);
        // std::cin.getline(body, MAX_LENGTH);  // 获取用户输入

        // char head[HEADER_LENGTH];
        // short body_length = strlen(body);
        // std::cout << "The input body data length is " << body_length << std::endl;
        // memcpy(head, &body_length, 2);
        // std::cout << "Send Data Header !" << body_length << std::endl;
        // boost::asio::write(sock, boost::asio::buffer(head, HEADER_LENGTH));  // 一次性发送包头数据，直到发送成功
        // std::cout << "Send Data Body !" << body_length << std::endl;
        // boost::asio::write(sock, boost::asio::buffer(body, body_length));  // 一次性发送包体数据，直到发送成功

        // char reply_header[HEADER_LENGTH];
        // char reply_body[MAX_LENGTH];
        // memset(reply_body, 0, MAX_LENGTH);
        // short reply_body_length = 0;
        // boost::asio::read(sock, boost::asio::buffer(reply_header, HEADER_LENGTH));  // 一次性发送包头数据，直到发送成功
        // memcpy(&reply_body_length, reply_header, HEADER_LENGTH);
        // std::cout << "The reply body data length is " << reply_body_length << std::endl;
        // boost::asio::read(sock, boost::asio::buffer(reply_body, reply_body_length));  // 一次性发送包头数据，直到发送成功
        // std::cout << "The reply body data is " << reply_body << std::endl;

        system("pause");
    }
    catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }
    

    return 0;
}