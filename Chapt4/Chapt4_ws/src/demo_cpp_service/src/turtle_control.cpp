#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "turtlesim/msg/pose.hpp"
#include "chapt4_interfaces/srv/patrol.hpp"
#include "rcl_interfaces/msg/set_parameters_result.hpp"

using Patrol = chapt4_interfaces::srv::Patrol;
using SetParametersResult = rcl_interfaces::msg::SetParametersResult;

class TurtleControlNode : public rclcpp::Node
{
public:
    explicit TurtleControlNode(const std::string &node_name) : Node(node_name)
    {
        this->declare_parameter("k", 1.0);
        this->declare_parameter("max_speed", 1.0);
        this->get_parameter("k", k_);
        this->get_parameter("max_speed", max_speed_);
        parameter_callback_handle_ = this->add_on_set_parameters_callback([&](
            const std::vector<rclcpp::Parameter> & parameters)
            ->SetParametersResult{
                SetParametersResult result;
                result.successful = true;
                for (const auto & parameter : parameters) {
                    RCLCPP_INFO(this->get_logger(), "更新参数的值%s=%f", parameter.get_name().c_str(), parameter.as_double());
                    if(parameter.get_name() == "k"){
                        k_ = parameter.as_double();
                    }
                    if(parameter.get_name() == "max_speed"){
                        max_speed_ = parameter.as_double();
                    }
                }
                return result;
        });
        
        // 创建服务
        patrol_service_ = this->create_service<Patrol>("patrol", [&](const Patrol::Request::SharedPtr request, Patrol::Response::SharedPtr response)->void{
            if(
                0<request->target_x && request->target_x<12.0f && 
                0<request->target_y && request->target_y<12.0f
            ){
                this->target_x_ = request->target_x;
                this->target_y_ = request->target_y;
                response->result = Patrol::Response::SUCCESS;
            }else{
                response->result = Patrol::Response::FAIL;
            }
        });
        velocity_publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);
        pose_subscriber_ = this->create_subscription<turtlesim::msg::Pose>("/turtle1/pose", 10, std::bind(&TurtleControlNode::on_pose_received_, this, std::placeholders::_1));
    }

private:
    void on_pose_received_(const turtlesim::msg::Pose::SharedPtr pose) // 参数：收到数据的共享指针
    {                
        // 1. 获取当前的位置
        auto current_x = pose->x;
        auto current_y = pose->y;
        RCLCPP_INFO(get_logger(), "Current position: x=%.2f, y=%.2f", current_x, current_y);

        // 2. 计算当前海龟位置跟目标位置之间的距离差和角速度
        auto distance = std::sqrt(
            std::pow(target_x_ - current_x, 2) + std::pow(target_y_ - current_y, 2));
        auto angle = std::atan2(target_y_ - current_y, target_x_ - current_x) - pose->theta;

        // 3. 控制策略
        auto msg = geometry_msgs::msg::Twist();
        if(distance > 0.1){
            if(fabs(angle) > 0.2){
                msg.angular.z = fabs(angle);
            }else{
                msg.linear.x = std::min(k_ * distance, max_speed_);
            }
        }
        
        velocity_publisher_->publish(msg);
    }

private:
    OnSetParametersCallbackHandle::SharedPtr parameter_callback_handle_;
    rclcpp::Service<Patrol>::SharedPtr patrol_service_;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr velocity_publisher_; // 发布者的智能指针
    rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr pose_subscriber_;  // 订阅者的智能指针
    double target_x_{1.0};
    double target_y_{1.0};
    double k_{1.0};         // 比例系数
    double max_speed_{3.0}; // 最大速度
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TurtleControlNode>("turtle_control");
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
