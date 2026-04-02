#include <iostream>
#include <memory>

int main()
{
    // 创建一个智能指针，指向一个字符串
    auto p1 = std::make_shared<std::string>("This is a str.");
    std::cout << "p1 的引用计数: " << p1.use_count() << "，指向内存地址：" << p1.get() << std::endl; // 1
    
    auto p2 = p1;
    std::cout << "p1 的引用计数: " << p1.use_count() << "，指向内存地址：" << p1.get() << std::endl; // 2
    std::cout << "p2 的引用计数: " << p2.use_count() << "，指向内存地址：" << p2.get() << std::endl; // 2

    p1.reset(); // 释放引用，p1 不再指向该内存
    std::cout << "p1 的引用计数: " << p1.use_count() << "，指向内存地址：" << p1.get() << std::endl; // 0
    std::cout << "p2 的引用计数: " << p2.use_count() << "，指向内存地址：" << p2.get() << std::endl; // 2

    std::cout << "p2 的指向内存地址数据：" << p2->c_str() << std::endl;

    return 0;
}