#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2/LinearMath/Quaternion.h"                                                                
#include "rclcpp/rclcpp.hpp"
#include "turtlesim/msg/pose.hpp"
#include <functional>
#include <memory>
#include "tf2_ros/transform_broadcaster.h"

using namespace std::chrono_literals;

class TfPublisher : public rclcpp::Node
{
public:
    TfPublisher() : Node("turtle_tf_broadcaster")
    {
        broadcast_ = std::make_shared<tf2_ros::TransformBroadcaster>(this);
        pose_sub_ = this->create_subscription<turtlesim::msg::Pose>(
            "/turtle1/pose", 10,
            std::bind(&TfPublisher::on_pose, this, std::placeholders::_1));
    }

private:
    std::shared_ptr<tf2_ros::TransformBroadcaster> broadcast_;
    rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr pose_sub_;
    void on_pose(const turtlesim::msg::Pose::SharedPtr msg);
};
void TfPublisher::on_pose(const turtlesim::msg::Pose::SharedPtr msg)
{
    geometry_msgs::msg::TransformStamped t;

    t.header.stamp = this->now();
    t.header.frame_id = "world";
    t.child_frame_id = "turtle1";

    t.transform.translation.x = msg->x;
    t.transform.translation.y = msg->y;
    t.transform.translation.z = 0.0;

    tf2::Quaternion q;
    q.setRPY(0.0, 0.0, msg->theta);

    t.transform.rotation.x = q.x();
    t.transform.rotation.y = q.y();
    t.transform.rotation.z = q.z();
    t.transform.rotation.w = q.w();

    broadcast_->sendTransform(t);
}  

int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<TfPublisher>());
    rclcpp::shutdown();
    return 0;
}