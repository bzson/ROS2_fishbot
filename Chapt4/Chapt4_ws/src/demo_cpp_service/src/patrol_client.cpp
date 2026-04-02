#include "rclcpp/rclcpp.hpp"
#include "chapt4_interfaces/srv/patrol.hpp"
#include <ctime>
#include <cstdlib>
#include <chrono>
#include "rcl_interfaces/msg/parameter.hpp"
#include "rcl_interfaces/msg/parameter_value.hpp"
#include "rcl_interfaces/msg/parameter_type.hpp"
#include "rcl_interfaces/srv/set_parameters.hpp"

using namespace std::chrono_literals; // 可以使用时间单位的字面量，10s 100ms 等
using Patrol = chapt4_interfaces::srv::Patrol;
using SetP = rcl_interfaces::srv::SetParameters;


class PatrolClient : public rclcpp::Node
{
public:
    explicit PatrolClient(const std::string &node_name) : Node(node_name)
    {
        srand(time(NULL)); // 初始化随机数种子
        patrol_client_ = this->create_client<Patrol>("patrol");
        timer_ = this->create_wall_timer(10s, [&]()->void{
            // 1. 检测服务端是否上线
            while (!this->patrol_client_->wait_for_service(1s))
            {
                if (!rclcpp::ok())
                {
                    RCLCPP_ERROR(this->get_logger(), "等待服务上线过程中，rclcpp挂了，我退下了");
                    return;
                }
                RCLCPP_INFO(this->get_logger(), "等待服务上线中......");
            }
            // 2. 构造请求的对象
            auto request = std::make_shared<Patrol::Request>();
            request->target_x = rand() % 15;
            request->target_y = rand() % 15;
            RCLCPP_INFO(this->get_logger(), "请求的目标点是：(%f, %f)", request->target_x, request->target_y);
            // 3. 发送请求
            this->patrol_client_->async_send_request(request, [&](
                rclcpp::Client<Patrol>::SharedFuture result_future)->void{
                auto response = result_future.get();
                if(response->result==Patrol::Response::SUCCESS){
                    RCLCPP_INFO(this->get_logger(), "请求巡逻目标点成功");
                }
                if(response->result==Patrol::Response::FAIL){
                    RCLCPP_INFO(this->get_logger(), "请求巡逻目标点失败");    
                }
            });
        });
    }
    /**
     * 创建客户端发送请求，返回结果
     */
    SetP::Response::SharedPtr call_set_parameters(const rcl_interfaces::msg::Parameter &parameter)
    {
        auto param_client_ = this->create_client<SetP>("/turtle_control/set_parameters");
        // 1. 检测服务端是否上线
        while (!param_client_->wait_for_service(1s))
        {
            if (!rclcpp::ok())
            {
                RCLCPP_ERROR(this->get_logger(), "等待服务上线过程中，rclcpp挂了，我退下了");
                return nullptr;
            }
            RCLCPP_INFO(this->get_logger(), "等待服务上线中......");
        }
        // 2. 构造请求的对象
        auto request = std::make_shared<SetP::Request>();
        request->parameters.push_back(parameter);
        // 3. 发送请求
        auto future = param_client_->async_send_request(request);
        rclcpp::spin_until_future_complete(this->get_node_base_interface(), future);
        auto response = future.get();
        return response;
    };

    /**更新参数K*/
    void update_server_param_k(double k){
        // 1. 创建一个参数对象
        auto param = rcl_interfaces::msg::Parameter();
        param.name = "k";
        // 2. 创建参数值对象并赋值
        auto param_value = rcl_interfaces::msg::ParameterValue();
        param_value.type = rcl_interfaces::msg::ParameterType::PARAMETER_DOUBLE;
        param_value.double_value = k;
        param.value = param_value;
        // 3. 请求更新参数并处理
        auto response = call_set_parameters(param);
        if(response == nullptr){
            RCLCPP_WARN(this->get_logger(), "参数修改失败");
            return;
        } else {
            for (auto result : response->results) {
                if (result.successful) {
                    RCLCPP_INFO(this->get_logger(), "参数k 已修改为：%f", k);
                } else {
                    RCLCPP_WARN(this->get_logger(), "参数k 失败原因：%s", result.reason.c_str());
                }
            }
        }
    }

private:
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Client<Patrol>::SharedPtr patrol_client_;
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<PatrolClient>("turtle_control");
    node->update_server_param_k(4.0);
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
