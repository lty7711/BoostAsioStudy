#include <iostream>
#include <string>
#include "boost/lexical_cast.hpp"
#include <memory>
#include <windows.h>

#include <iostream>
#include <json/json.h>
#include <json/value.h>
#include <json/reader.h>

#define STR(name) (#name)

int main()
{
    // 设置控制台输入输出为 UTF-8
    // SetConsoleCP(65001);        // 输入
    // SetConsoleOutputCP(65001);  // 输出

    // using namespace std;
    // cout << "Enter your weight: ";
    // std::shared_ptr<int> a = shared_ptr<int>(new int(3));
    // std::cout << STR(a) << " = " << *a << std::endl;
    // [a](){
    //     std::cout << "val catch: " << a.use_count() << std::endl;
    // }();

    // [&a](){
    //     std::cout << "address catch: " << a.use_count() << std::endl;
    // }();
    // float weight;
    // cin >> weight;
    // string gain = "A 10% increase raises ";
    // string wt = boost::lexical_cast<string> (weight);
    // gain = gain + wt + " to ";      // string operator()
    // weight = 1.1 * weight;
    // gain = gain + boost::lexical_cast<string>(weight) + ".";
    // cout << gain << endl;
    Json::Value root;
    root["id"] = 1001;
    root["data"] = "hello world";
    std::string request = root.toStyledString();
    std::cout << "request is " << request << std::endl;
    Json::Value root2;
    Json::Reader reader;
    reader.parse(request, root2);
    std::cout << "msg id is " << root2["id"] << " msg is " << root2["data"] << std::endl;

    system("pause");
    return 0;
}