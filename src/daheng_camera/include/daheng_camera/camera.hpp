#ifndef DAHENG_CAMERA__CAMERA_HPP_
#define DAHENG_CAMERA__CAMERA_HPP_

#include <string>

#include "rclcpp/rclcpp.hpp"
#include "GxIAPI.h"

namespace daheng_camera
{

/// 把 yaml 的参数打成一个包
struct Config
{
  double exposure_us{1000.0};
  double fps{30.0};
  double gain_db{0.0};
  int save_every_n{30};      // 每 N 帧存一张，0 = 不存
  std::string out_dir{"."};
  double balance_r{1.0};     // 白平衡 R 通道系数
  double balance_g{1.0};     // 白平衡 G 通道系数
  double balance_b{1.0};     // 白平衡 B 通道系数
};

/// 判断调用是否成功
bool gx_ok(GX_STATUS st, const char * what, const rclcpp::Logger & lg);

/// 把 yaml 里的参数下发给相机
bool configure(GX_DEV_HANDLE handle, const Config & c, const rclcpp::Logger & lg);

}

#endif  // DAHENG_CAMERA__CAMERA_HPP_
