#include <iostream>
#include <cstdlib>
#include <boost/asio.hpp>
#include <set>
#include <memory>
#include "server.h"

/**
 * 客户端一般不需要写成异步，一般只有服务端需要写成异步的
 * 
 * 
 */

/**
    时间线：
    T1: 客户端正常发送数据，服务器收到
    T2: 服务器准备回写数据，调用 async_write()  
    T3: 客户端突然断开连接（Ctrl+C 或网络断开）
    T4: TCP层检测到连接断开，同时触发两个事件：
        - 写操作失败 → CallBackFunWrite(ec != 0) → delete this
        - 读就绪事件 → CallBackFunRead(ec != 0) → delete this

    // 当客户端断开时：
    1. 正在进行的 async_write 检测到连接错误
    → 立即调用 CallBackFunWrite(ec = connection_reset)
    
    2. 同时，TCP协议栈会发送 FIN 包表示连接关闭
    → socket变为"读就绪"状态（有EOF可读）
    → 调用 CallBackFunRead(ec = eof 或 connection_reset)
   
    // 两个回调几乎同时执行！
 
 */

int main(int argc, char* argv[])
{
    try {
        boost::asio::io_context ioc;
        /*
            SIGINT      触发方式 Ctrl + C
            SIGTERM     触发方式 kill <pid>
        */ 
        boost::asio::signal_set signals(ioc, SIGINT, SIGTERM);
        signals.async_wait([&ioc](const auto& ec, auto sig) {
            ioc.stop();
            system("pause");
            });
        Server s(ioc, 10086);  // 指定端口
        // io.run
        ioc.run();   // 运行
    }
    catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << "\n";
    }
    return 0;
}