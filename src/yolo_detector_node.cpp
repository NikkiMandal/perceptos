#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <vision_msgs/msg/detection2_d_array.hpp>
#include <vision_msgs/msg/detection2_d.hpp>
#include <vision_msgs/msg/object_hypothesis_with_pose.hpp>
#include <cv_bridge/cv_bridge.h>
#include "perceptos/yolo_inference.hpp"

class YOLODetectorNode : public rclcpp::Node {
public:
    YOLODetectorNode() : Node("yolo_detector") {
        this->declare_parameter("model_path", "yolo11n.onnx");
        this->declare_parameter("confidence_threshold", 0.5);
        this->declare_parameter("nms_threshold", 0.45);

        std::string model_path = this->get_parameter("model_path").as_string();
        float conf_threshold = this->get_parameter("confidence_threshold").as_double();
        float nms_threshold = this->get_parameter("nms_threshold").as_double();

        RCLCPP_INFO(this->get_logger(), "Initializing YOLO...");
        RCLCPP_INFO(this->get_logger(), "Model: %s", model_path.c_str());

        try {
            yolo_ = std::make_unique<perceptos::YOLOInference>(model_path, conf_threshold, nms_threshold);
            RCLCPP_INFO(this->get_logger(), "YOLO initialized!");
        } catch (const std::exception& e) {
            RCLCPP_ERROR(this->get_logger(), "Failed: %s", e.what());
            throw;
        }

        image_sub_ = this->create_subscription<sensor_msgs::msg::Image>(
            "/camera/image_raw", 10,
            std::bind(&YOLODetectorNode::imageCallback, this, std::placeholders::_1)
        );

        detection_pub_ = this->create_publisher<vision_msgs::msg::Detection2DArray>("/yolo/detections", 10);
        viz_pub_ = this->create_publisher<sensor_msgs::msg::Image>("/yolo/visualization", 10);

        RCLCPP_INFO(this->get_logger(), "Ready! Waiting for images...");
    }

private:
    void imageCallback(const sensor_msgs::msg::Image::SharedPtr msg) {
        cv_bridge::CvImagePtr cv_ptr;
        try {
            cv_ptr = cv_bridge::toCvCopy(msg, sensor_msgs::image_encodings::BGR8);
        } catch (cv_bridge::Exception& e) {
            RCLCPP_ERROR(this->get_logger(), "cv_bridge error: %s", e.what());
            return;
        }

        auto start = this->now();
        std::vector<perceptos::Detection> detections = yolo_->detect(cv_ptr->image);
        auto end = this->now();
        
        double time_ms = (end - start).seconds() * 1000.0;
        RCLCPP_INFO(this->get_logger(), "Detected %zu objects in %.1f ms", detections.size(), time_ms);

        publishDetections(detections, msg->header);
        publishVisualization(cv_ptr->image, detections, msg->header);
    }

    void publishDetections(const std::vector<perceptos::Detection>& detections, const std_msgs::msg::Header& header) {
        auto det_msg = vision_msgs::msg::Detection2DArray();
        det_msg.header = header;

        for (const auto& det : detections) {
            vision_msgs::msg::Detection2D detection;
            detection.bbox.center.position.x = det.bbox.x + det.bbox.width / 2.0;
            detection.bbox.center.position.y = det.bbox.y + det.bbox.height / 2.0;
            detection.bbox.size_x = det.bbox.width;
            detection.bbox.size_y = det.bbox.height;

            vision_msgs::msg::ObjectHypothesisWithPose hypothesis;
            hypothesis.hypothesis.class_id = det.class_name;
            hypothesis.hypothesis.score = det.confidence;
            detection.results.push_back(hypothesis);

            det_msg.detections.push_back(detection);
        }

        detection_pub_->publish(det_msg);
    }

    void publishVisualization(cv::Mat& image, const std::vector<perceptos::Detection>& detections, const std_msgs::msg::Header& header) {
        for (const auto& det : detections) {
            cv::Scalar color((det.class_id * 50) % 255, (det.class_id * 100) % 255, (det.class_id * 150) % 255);
            cv::rectangle(image, det.bbox, color, 2);

            std::string label = det.class_name + " " + std::to_string(static_cast<int>(det.confidence * 100)) + "%";
            cv::putText(image, label, cv::Point(det.bbox.x, det.bbox.y - 5),
                       cv::FONT_HERSHEY_SIMPLEX, 0.5, color, 2);
        }

        auto viz_msg = cv_bridge::CvImage(header, "bgr8", image).toImageMsg();
        viz_pub_->publish(*viz_msg);
    }

    rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;
    rclcpp::Publisher<vision_msgs::msg::Detection2DArray>::SharedPtr detection_pub_;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr viz_pub_;
    std::unique_ptr<perceptos::YOLOInference> yolo_;
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<YOLODetectorNode>());
    rclcpp::shutdown();
    return 0;
}