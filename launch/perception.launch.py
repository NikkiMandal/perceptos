from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='perceptos',
            executable='yolo_detector',
            name='yolo_detector',
            parameters=[{
                'model_path': 'yolo11n.onnx',
                'confidence_threshold': 0.5,
                'nms_threshold': 0.45
            }],
            output='screen'
        ),
        Node(
            package='perceptos',
            executable='vlm_reasoning_node.py',
            name='vlm_reasoning',
            output='screen'
        )
    ])