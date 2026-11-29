#include "tf2_ros/static_transform_broadcaster.h"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2/LinearMath/Quaternion.h"                                                                
#include "rclcpp/rclcpp.hpp"

class StaticTFBroadcaster : public rclcpp::Node
{
public:
    StaticTFBroadcaster() : Node("static_tf_broadcaster")
    {
        broadcast_ = std::make_shared<tf2_ros::StaticTransformBroadcaster>(this);
        pub_static_tf();
    }

private:
    std::shared_ptr<tf2_ros::StaticTransformBroadcaster> broadcast_;
    void pub_static_tf();
};

void StaticTFBroadcaster::pub_static_tf() {
  geometry_msgs::msg::TransformStamped t;     
  t.header.stamp    = this->now();
  t.header.frame_id = "base_link";
  t.child_frame_id  = "laser";
 
  t.transform.translation.x = 0.35;  
  t.transform.translation.y = 0.00;
  t.transform.translation.z = 0.18;
 
  tf2::Quaternion q;
  q.setRPY(0, 0.1745, 0);  
  t.transform.rotation.x = q.x();
  t.transform.rotation.y = q.y();
  t.transform.rotation.z = q.z();
  t.transform.rotation.w = q.w();
 
  broadcast_->sendTransform(t);       
}
    
int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<StaticTFBroadcaster>());
    rclcpp::shutdown();
    return 0;
}