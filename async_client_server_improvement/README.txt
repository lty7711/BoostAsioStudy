伪闭包延长连接生命周期

对 async_client_server 工程中Server端的二次析构问题，进行修复 

基于 enable_shared_from_this 进行修复

需要使用 enable_shared_from_this 的原因
在现代C++开发中，你是否遇到过这样的困境：在一个已经被shared_ptr管理的对象内部，需要获取指向自己的shared_ptr？
直觉告诉我们可以简单地使用shared_ptr<T>(this)，但这样做会导致灾难性的后果——同一个对象被两个独立的shared_ptr控制块管理，
最终导致双重删除！


                    