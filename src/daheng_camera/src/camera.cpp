#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include <opencv2/opencv.hpp>
#include "rclcpp/rclcpp.hpp"
#include "GxIAPI.h"
#include "daheng_camera/camera.hpp"

namespace daheng_camera
{
bool gx_ok(GX_STATUS st, const char * what, const rclcpp::Logger & lg)//判断调用是否成功
{
  if (st == GX_STATUS_SUCCESS) {return true;}
  RCLCPP_ERROR(lg, "%s 失败 (GX_STATUS=%d)", what, static_cast<int>(st));
  return false;
}
/// 把 yaml 里的参数下发给相机
bool configure(GX_DEV_HANDLE handle, const Config & c, const rclcpp::Logger & lg)
{
  if (!gx_ok(GXSetEnum(handle, GX_ENUM_ACQUISITION_MODE, GX_ACQ_MODE_CONTINUOUS),
    "设置采集模式", lg)) {return false;}//连续采集模式
  if (!gx_ok(GXSetEnum(handle, GX_ENUM_TRIGGER_MODE, GX_TRIGGER_MODE_OFF),
    "关闭触发模式", lg)) {return false;}//关外部触发
  if (!gx_ok(GXSetEnum(handle, GX_ENUM_EXPOSURE_AUTO, GX_EXPOSURE_AUTO_OFF),
    "关闭自动曝光", lg)) {return false;}//关自动曝光
  if (!gx_ok(GXSetFloat(handle, GX_FLOAT_EXPOSURE_TIME, c.exposure_us),
    "设置曝光时间", lg)) {return false;}//设曝光时间
  if (!gx_ok(GXSetEnum(handle, GX_ENUM_GAIN_SELECTOR, GX_GAIN_SELECTOR_ALL),
    "选择增益通道", lg)) {return false;}//增益作用到全部通道
  if (!gx_ok(GXSetFloat(handle, GX_FLOAT_GAIN, c.gain_db),
    "设置增益", lg)) {return false;}//设增益
  // 帧率：必须先打开帧率控制模式，否则设值会被静默忽略
  if (!gx_ok(GXSetEnum(handle, GX_ENUM_ACQUISITION_FRAME_RATE_MODE,
    GX_ACQUISITION_FRAME_RATE_MODE_ON), "打开帧率控制", lg)) {return false;}//打开帧率控制开关
  if (!gx_ok(GXSetFloat(handle, GX_FLOAT_ACQUISITION_FRAME_RATE, c.fps),
    "设置帧率", lg)) {return false;}//设帧率

  // 白平衡：先关自动，再逐通道设置 R/G/B 的比值
  if (!gx_ok(GXSetEnum(handle, GX_ENUM_BALANCE_WHITE_AUTO, GX_BALANCE_WHITE_AUTO_OFF),
    "关闭自动白平衡", lg)) {return false;}
  if (!gx_ok(GXSetEnum(handle, GX_ENUM_BALANCE_RATIO_SELECTOR, GX_BALANCE_RATIO_SELECTOR_RED),
    "选择 R 通道", lg)) {return false;}
  if (!gx_ok(GXSetFloat(handle, GX_FLOAT_BALANCE_RATIO, c.balance_r),
    "设置 R 白平衡", lg)) {return false;}
  if (!gx_ok(GXSetEnum(handle, GX_ENUM_BALANCE_RATIO_SELECTOR, GX_BALANCE_RATIO_SELECTOR_GREEN),
    "选择 G 通道", lg)) {return false;}
  if (!gx_ok(GXSetFloat(handle, GX_FLOAT_BALANCE_RATIO, c.balance_g),
    "设置 G 白平衡", lg)) {return false;}
  if (!gx_ok(GXSetEnum(handle, GX_ENUM_BALANCE_RATIO_SELECTOR, GX_BALANCE_RATIO_SELECTOR_BLUE),
    "选择 B 通道", lg)) {return false;}
  if (!gx_ok(GXSetFloat(handle, GX_FLOAT_BALANCE_RATIO, c.balance_b),
    "设置 B 白平衡", lg)) {return false;}
  return true;
}
}  // namespace daheng_camera

using namespace daheng_camera;

int main(int argc, char ** argv)//ROS 程序标准入口
{
  rclcpp::init(argc, argv);//初始化 ROS，接管命令行参数
  auto node = std::make_shared<rclcpp::Node>("dxi_camera");//节点名 ↑ 必须和 yaml 顶层 key 一模一样
  auto lg = node->get_logger();//拿日志句柄，供 RCLCPP_INFO 用

  //初始化大恒 SDK
  if (!gx_ok(GXInitLib(), "初始化 SDK", lg)) {
    RCLCPP_ERROR(lg, "SDK 初始化失败，检查是否装了 Galaxy SDK");
    rclcpp::shutdown();
    return 1;
  }

  //读 yaml
  Config cfg;
  cfg.exposure_us  = node->declare_parameter<double>("exposure_time", 1000.0);
  cfg.fps          = node->declare_parameter<double>("fps", 30.0);
  cfg.gain_db      = node->declare_parameter<double>("gain", 0.0);
  cfg.save_every_n = node->declare_parameter<int>("save_every_n", 30);
  cfg.out_dir      = node->declare_parameter<std::string>("out_dir", ".");
  cfg.balance_r    = node->declare_parameter<double>("balance_r", 1.0);
  cfg.balance_g    = node->declare_parameter<double>("balance_g", 1.0);
  cfg.balance_b    = node->declare_parameter<double>("balance_b", 1.0);
  RCLCPP_INFO(lg,
    "yaml: exposure=%.1f us, fps=%.1f, gain=%.2f dB, save_every_n=%d, out_dir=%s, "
    "balance R=%.2f G=%.2f B=%.2f",
    cfg.exposure_us, cfg.fps, cfg.gain_db, cfg.save_every_n, cfg.out_dir.c_str(),
    cfg.balance_r, cfg.balance_g, cfg.balance_b);

  //打开设备
  GX_DEV_HANDLE handle = nullptr; //相机句柄
  if (!gx_ok(GXOpenDeviceByIndex(1, &handle), "打开设备", lg)) {
    RCLCPP_ERROR(lg, "打不开相机。检查：① USB3 线是否插在蓝色口 ② USB 权限 "
                     "③ 有没有别的程序占用");
    GXCloseLib();//SDK 已初始化，退出前必须释放
    rclcpp::shutdown();
    return 1;
  }

  char model[128] = {0};
  char sn[128] = {0};
  size_t len = sizeof(model);
  if (!gx_ok(GXGetString(handle, GX_STRING_DEVICE_MODEL_NAME, model, &len), "读型号", lg)) {
    RCLCPP_WARN(lg, "读不到型号，不影响采集");
  }
  len = sizeof(sn);//必须重置，SDK 用它回传实际长度
  if (!gx_ok(GXGetString(handle, GX_STRING_DEVICE_SERIAL_NUMBER, sn, &len), "读SN", lg)) {
    RCLCPP_WARN(lg, "读不到 SN，不影响采集");
  }
  RCLCPP_INFO(lg, "相机型号 %s  SN %s", model, sn);

  GXSetAcqusitionBufferNumber(handle, 50);   //若报未定义，按 GxIAPI.h 里的实际拼写改

  //下发参数
  if (!configure(handle, cfg, lg)) {
    GXCloseDevice(handle);
    GXCloseLib();
    rclcpp::shutdown();
    return 1;
  }

  //开流
  if (!gx_ok(GXSendCommand(handle, GX_COMMAND_ACQUISITION_START), "开流", lg)) {
    GXCloseDevice(handle);
    GXCloseLib();
    rclcpp::shutdown();
    return 1;
  }
  RCLCPP_INFO(lg, "开始连续采集，Ctrl+C 退出");

  //取 -> 用 -> 还
  long long total = 0;
  int saved = 0;
  int in_window = 0;
  auto t_last = std::chrono::steady_clock::now();

  while (rclcpp::ok()) {
    PGX_FRAME_BUFFER frame = nullptr;
    if (GXDQBuf(handle, &frame, 1000) != GX_STATUS_SUCCESS) {
      RCLCPP_WARN(lg, "取帧超时/失败");
      continue;
    }

    const int w = frame->nWidth;
    const int h = frame->nHeight;
    const size_t bytes = frame->nImgSize;

    // 先拷贝，因为还了格子之后内存会被下一帧覆盖
    std::vector<unsigned char> raw(bytes);
    std::memcpy(raw.data(), frame->pImgBuf, bytes);
    const int pixel_format = frame->nPixelFormat;

    // 立刻归还，处理放到后面，不占着缓冲区
    GXQBuf(handle, frame);

    // 每 N 帧存一张，验证采集真的在出图
    if (cfg.save_every_n > 0 && total % cfg.save_every_n == 0) {
      cv::Mat img(h, w, CV_8UC1, raw.data());
      char name[512];
      const bool is_bayer = (pixel_format == GX_PIXEL_FORMAT_BAYER_RG8) ||
                            (pixel_format == GX_PIXEL_FORMAT_BAYER_GR8) ||
                            (pixel_format == GX_PIXEL_FORMAT_BAYER_GB8) ||
                            (pixel_format == GX_PIXEL_FORMAT_BAYER_BG8);
      if (is_bayer) {
        // 只给"人看"的转换。真实链路里 finder 要的就是原始 Bayer，别在这里改流程
        cv::Mat bgr;
        cv::cvtColor(img, bgr, cv::COLOR_BayerRG2BGR);   // 颜色偏了就换 BayerBG2BGR
        std::snprintf(name, sizeof(name), "%s/bgr_%04d.png", cfg.out_dir.c_str(), saved);
        cv::imwrite(name, bgr);
      } else {
        std::snprintf(name, sizeof(name), "%s/raw_%04d.png", cfg.out_dir.c_str(), saved);
        cv::imwrite(name, img);
      }
      ++saved;
    }

    ++total;
    ++in_window;

    const auto now = std::chrono::steady_clock::now();
    const double dt = std::chrono::duration<double>(now - t_last).count();
    if (dt >= 2.0) {
      RCLCPP_INFO(lg, "实测 %.2f fps | 已取 %lld 帧 | 已存 %d 张 | 分辨率 %dx%d",
        in_window / dt, total, saved, w, h);
      in_window = 0;
      t_last = now;
    }
  }

  //收尾
  GXSendCommand(handle, GX_COMMAND_ACQUISITION_STOP);
  GXCloseDevice(handle);
  GXCloseLib();//释放 SDK
  RCLCPP_INFO(lg, "已停流并释放相机");
  rclcpp::shutdown();
  return 0;
}
