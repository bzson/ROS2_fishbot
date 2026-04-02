#include "rclcpp/rclcpp.hpp"

int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<rclcpp::Node>("cpp_node");
    RCLCPP_INFO(node->get_logger(), "你好 C++ 节点！");
    rclcpp::spin(node);	// 启动节点并不断循环检测处理事件
    rclcpp::shutdown();	// 清理资源
    return 0;
}