#!/usr/bin/env python3
"""
VLM Reasoning Node (Placeholder)
TODO: Implement Moondream2 inference
"""

import rclpy
from rclpy.node import Node
from sensor_msgs.msg import Image
from vision_msgs.msg import Detection2DArray
from std_msgs.msg import String

class VLMReasoningNode(Node):
    def __init__(self):
        super().__init__('vlm_reasoning')
        
        self.get_logger().info('VLM Reasoning Node (Placeholder)')
        self.get_logger().info('TODO: Implement Moondream2 VLM inference')
        
        # Subscribers
        self.image_sub = self.create_subscription(Image, '/camera/image_raw', self.image_callback, 10)
        self.det_sub = self.create_subscription(Detection2DArray, '/yolo/detections', self.detection_callback, 10)
        
        # Publisher
        self.reasoning_pub = self.create_publisher(String, '/vlm/reasoning', 10)
        
        # Timer (2 Hz reasoning)
        self.timer = self.create_timer(0.5, self.reasoning_callback)
        
        self.latest_detections = []
        
    def image_callback(self, msg):
        pass  # TODO: Store image
        
    def detection_callback(self, msg):
        self.latest_detections = [det.results[0].hypothesis.class_id for det in msg.detections]
        
    def reasoning_callback(self):
        if not self.latest_detections:
            return
            
        # Placeholder reasoning
        reasoning = f"Detected objects: {', '.join(self.latest_detections)}. VLM reasoning coming soon!"
        
        msg = String()
        msg.data = reasoning
        self.reasoning_pub.publish(msg)
        self.get_logger().info(f'Reasoning: {reasoning}')

def main(args=None):
    rclpy.init(args=args)
    node = VLMReasoningNode()
    rclpy.spin(node)
    node.destroy_node()
    rclpy.shutdown()

if __name__ == '__main__':
    main()