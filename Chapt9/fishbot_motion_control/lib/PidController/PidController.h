#ifndef __PID_CONTROLLER_H__
#define __PID_CONTROLLER_H__

class PidController { // 定义一个PID控制器类
public:
  PidController() = default;                   // 默认构造函数
  PidController(float kp, float ki, float kd); // 构造函数，传入PID参数

private:
  // PID 参数，可以调节的
  float target_;              // 目标值
  float out_min_;             // 输出下限
  float out_max_;             // 输出上限
  float kp_;                  // 比例系数
  float ki_;                  // 积分系数
  float kd_;                  // 微分系数
  float intergral_up_ = 2500; // 积分上限
  // PID 中间过程值
  float error_;      // 误差
  float error_sum_;  // 误差和
  float derror_;     // 误差变化量
  float prev_error_; // 上一次的误差

public:
  float update(float current); // 提供当前值，返回下次输出值，也就是PID的结果
  void update_target(float target);              // 更新目标值
  void update_pid(float kp, float ki, float kd); // 更新PID参数
  void reset();                                  // 重置PID
  void out_limit(float min, float max);          // 设置输出限制
};

#endif // __PID_CONTROLLER_H__