#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp" // 提供消息接口
#include "tf2/LinearMath/Quaternion.h" // 提供tf2::Quaternion类
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp" // 提供消息类型转换函数
#include "tf2_ros/transform_listener.h" // 提供坐标监听器类
#include "tf2_ros/buffer.h" // 提供TF缓存类 Buffer
#include "tf2/utils.h" // 提供四元数转欧拉角的函数
#include <chrono> // 引入时间相关头文件

using namespace std::chrono_literals; // 使用时间单位的字面量

class TFListener: public rclcpp::Node
{
private:
    std::shared_ptr<tf2_ros::TransformListener> listener_;
    rclcpp::TimerBase::SharedPtr timer_;
    std::shared_ptr<tf2_ros::Buffer> buffer_;
public:
    TFListener() : Node("tf_listener")
    {
        this->buffer_ = std::make_shared<tf2_ros::Buffer>(this->get_clock());
        this->listener_ = std::make_shared<tf2_ros::TransformListener>(*buffer_, this);
        timer_ = this->create_wall_timer(5s, std::bind(&TFListener::getTransform, this));
    };

    void getTransform(){
        // 到 buffer_ 里查询坐标关系
        try
        {
            // 查询坐标关系
            const auto transform = buffer_->lookupTransform("base_link", "target_point", this->get_clock()->now(), 
            rclcpp::Duration::from_seconds(1.0f));
            // 获取查询结果
            const auto &translation = transform.transform.translation;
            const auto &rotation = transform.transform.rotation;
            double y,p,r;
            tf2::getEulerYPR(rotation, y ,p, r); // 四元数转欧拉角
            RCLCPP_INFO(this->get_logger(), "平移：%f, %f, %f", translation.x, translation.y, translation.z);
            RCLCPP_INFO(this->get_logger(), "旋转：%f, %f, %f", y, p, r);
        }
        catch(tf2::TransformException &ex)
        {
            RCLCPP_WARN(this->get_logger(), "异常：%s", ex.what()); // 处理异常
        }
    }
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TFListener>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}