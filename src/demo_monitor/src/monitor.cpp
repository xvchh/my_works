#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"
#include <unistd.h>
#include <fstream>

using std::placeholders::_1;

class Subscriber : public rclcpp::Node
{
public:
    Subscriber() : Node("monitor")
    {
        subscription_ = this->create_subscription<std_msgs::msg::String>(
            "chatter", 10, std::bind(&Subscriber::topic_callback, this, _1));
        RCLCPP_INFO(this->get_logger(), "[monitor] started, pid=%d", getpid());
        
        exit_timer_ = this->create_wall_timer(
            std::chrono::seconds(15),
            [this]() {
                RCLCPP_INFO(this->get_logger(), "[monitor] 运行满 15 秒，主动退出");
                rclcpp::shutdown();
            });
    }

private:
    void topic_callback(const std_msgs::msg::String & msg) const
    {
        std::ofstream ofs("monitor_log.txt", std::ios::app);
        ofs << msg.data << std::endl;
    }
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;
    rclcpp::TimerBase::SharedPtr exit_timer_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<Subscriber>();
    rclcpp::spin(node);
    RCLCPP_INFO(node->get_logger(), "[monitor] shutting down gracefully");
    rclcpp::shutdown();
    return 0;
}