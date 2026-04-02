#include <memory>
#include <vector>

#include "nav2_msgs/action/navigate_to_pose.hpp"  // 导入导航动作消息的头文件
#include "nav2_msgs/action/follow_waypoints.hpp"  // 导入导航动作消息的头文件
#include "rclcpp/rclcpp.hpp"  // 导入ROS 2的C++客户端库
#include "rclcpp_action/rclcpp_action.hpp"  // 导入ROS 2的C++ Action客户端库
#include "geometry_msgs/msg/pose_stamped.hpp" // 导入位姿消息类型

using NavigationPoseAction = nav2_msgs::action::NavigateToPose;  // 定义导航动作类型为NavigateToPose
using NavigationAction = nav2_msgs::action::FollowWaypoints;  // 定义导航动作类型为FollowWaypoints
using PoseStamped = geometry_msgs::msg::PoseStamped; // 定义位姿消息类型

class FollowWaypointsClient : public rclcpp::Node {
  public:
  using NavigationActionClient = rclcpp_action::Client<NavigationAction>;  // 定义导航动作客户端类型
  using NavigationActionGoalHandle =
      rclcpp_action::ClientGoalHandle<NavigationAction>;  // 定义导航动作目标句柄类型

  FollowWaypointsClient() : Node("follow_waypoints_client") {
    // 创建导航动作客户端
    action_client_ = rclcpp_action::create_client<NavigationAction>(
        this, "follow_waypoints");
  }

  void sendGoal() {
    // 等待导航动作服务器上线，等待时间为5秒
    while (!action_client_->wait_for_action_server(std::chrono::seconds(5))) {
      RCLCPP_INFO(get_logger(), "等待Action服务上线。");
    }
    
    // 创建目标消息
    auto goal_msg = NavigationAction::Goal();
    
    // 创建多个路点
    std::vector<PoseStamped> waypoints;
    
    // 第一个路点
    PoseStamped pose1;
    pose1.header.stamp = this->now();
    pose1.header.frame_id = "map";
    pose1.pose.position.x = 1.0;
    pose1.pose.position.y = 1.0;
    pose1.pose.orientation.w = 1.0;
    waypoints.push_back(pose1);
    
    // 第二个路点
    PoseStamped pose2;
    pose2.header.stamp = this->now();
    pose2.header.frame_id = "map";
    pose2.pose.position.x = 2.0;
    pose2.pose.position.y = 2.0;
    pose2.pose.orientation.w = 1.0;
    waypoints.push_back(pose2);
    
    // 第三个路点
    PoseStamped pose3;
    pose3.header.stamp = this->now();
    pose3.header.frame_id = "map";
    pose3.pose.position.x = 1.0;
    pose3.pose.position.y = 2.0;
    pose3.pose.orientation.w = 1.0;
    waypoints.push_back(pose3);
    
    // 设置路点序列到目标消息中
    goal_msg.poses = waypoints;

    auto send_goal_options =
        rclcpp_action::Client<NavigationAction>::SendGoalOptions();
    // 设置请求目标结果回调函数
    send_goal_options.goal_response_callback =
        [this](NavigationActionGoalHandle::SharedPtr goal_handle) {
          if (goal_handle) {
            RCLCPP_INFO(get_logger(), "路点序列已被服务器接收");
          } else {
            RCLCPP_ERROR(get_logger(), "路点序列被服务器拒绝");
          }
        };
    // 设置移动过程反馈回调函数
    send_goal_options.feedback_callback =
        [this](
            NavigationActionGoalHandle::SharedPtr goal_handle,
            const std::shared_ptr<const NavigationAction::Feedback> feedback) {
          (void)goal_handle;  // 假装调用，避免 warning: unused
          RCLCPP_INFO(this->get_logger(), "当前路点索引: %d", 
                      feedback->current_waypoint);
        };
    // 设置执行结果回调函数
    send_goal_options.result_callback =
        [this](const NavigationActionGoalHandle::WrappedResult& result) {
          switch (result.code) {
            case rclcpp_action::ResultCode::SUCCEEDED:
              RCLCPP_INFO(this->get_logger(), "路点导航成功完成！");
              break;
            case rclcpp_action::ResultCode::ABORTED:
              RCLCPP_ERROR(this->get_logger(), "路点导航被中止！");
              break;
            case rclcpp_action::ResultCode::CANCELED:
              RCLCPP_WARN(this->get_logger(), "路点导航被取消！");
              break;
            default:
              RCLCPP_ERROR(this->get_logger(), "未知的结果代码");
              break;
          }
          
          // 打印成功访问的路点
          if (!result.result->missed_waypoints.empty()) {
            RCLCPP_WARN(this->get_logger(), "有 %zu 个路点未能成功访问",
                       result.result->missed_waypoints.size());
          }
        };
    // 发送导航路点序列
    RCLCPP_INFO(this->get_logger(), "发送 %zu 个路点的导航请求", waypoints.size());
    action_client_->async_send_goal(goal_msg, send_goal_options);
  }
 
  NavigationActionClient::SharedPtr action_client_;
};
 
int main(int argc, char** argv) {
  rclcpp::init(argc, argv);
  auto node = std::make_shared<FollowWaypointsClient>();
  node->sendGoal();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
