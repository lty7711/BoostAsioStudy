#include <memory>
#include <mutex>
#include <iostream>

template <typename T>
class Singleton {
protected:
    Singleton() = default;
    // 析构函数也设置成受保护的，外部不可以使用delete m_instance.get() 删除
    ~Singleton() {
        std::cout << "this is singleton destruct" << std::endl;
    }
    Singleton(const Singleton<T>&) = delete;
    Singleton& operator=(const Singleton<T>& st) = delete;
    static std::shared_ptr<T> m_instance;  // 默认返回的单例
public:
    static std::shared_ptr<T> GetInstance() {
        // 只会调用一次 call_once 内部有互斥量
        static std::once_flag s_flag;
        std::call_once(s_flag, []() {  // 第一次调用会将s_flag标记为已调用
            m_instance = std::shared_ptr<T>(new T);
            });
        return m_instance;
    }

    void PrintAddress() {
        std::cout << m_instance.get() << endl;
    }

    
};

template <typename T>
std::shared_ptr<T> Singleton<T>::m_instance = nullptr;