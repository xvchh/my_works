#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "tf2_ros/buffer.h"
#include "tf2_ros/transform_listener.h"
#include "geometry_msgs/msg/transform_stamped.hpp"

using namespace std::chrono_literals;

class TfListener : public rclcpp::Node
{
public:
    TfListener() : Node("tf_listener")
    {
        buffer_ = std::make_unique<tf2_ros::Buffer>(this->get_clock());
        listener_ = std::make_shared<tf2_ros::TransformListener>(*buffer_, this);
        timer_ = this->create_wall_timer(1s, std::bind(&TfListener::on_timer, this));

        RCLCPP_INFO(this->get_logger(), "监听 base_link -> laser,每 1 秒打印一次");
    }

private:
    void on_timer()
    {
        try
        {
            auto tf = buffer_->lookupTransform("base_link", "laser", tf2::TimePointZero);

            auto t = tf.transform.translation;

            auto r = tf.transform.rotation;  

            RCLCPP_INFO(this->get_logger(), "translation: %.2f %.2f %.2f",
                  t.x, t.y, t.z);
            RCLCPP_INFO(this->get_logger(), "rotation:    %.2f %.2f %.2f %.2f",
                  r.x, r.y, r.z, r.w);

        }
        catch (const tf2::TransformException & ex)
        {
            RCLCPP_WARN(this->get_logger(), "查不到变换: %s", ex.what());
        }
    }

    std::unique_ptr<tf2_ros::Buffer> buffer_;
    std::shared_ptr<tf2_ros::TransformListener> listener_;
    rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<TfListener>());
    rclcpp::shutdown();
    return 0;
}