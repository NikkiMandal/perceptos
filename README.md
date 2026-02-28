# PerceptOS: Semantic Perception for Edge Robotics

> Real-time object detection meets vision-language reasoning in production-ready ROS2 architecture.

🚧 **Project Status:** In Active Development

## Overview

PerceptOS is a hybrid perception system that combines:
- **Fast Object Detection** (YOLO, 40+ FPS)
- **Semantic Reasoning** (Vision-Language Models)
- **ROS2 Integration** (Standard message types)
- **Edge Deployment** (Raspberry Pi, Jetson Nano)

## Quick Start
```bash
# Build
colcon build --packages-select perceptos

# Run
ros2 launch perceptos perception.launch.py
```

## Documentation

- [Quick Start Guide](docs/QUICKSTART.md)
- [API Documentation](docs/API.md)
- [Edge Deployment](docs/DEPLOYMENT.md)

## Author

**Nikita Vinod Mandal**
- GitHub: [@NikkiMandal](https://github.com/NikkiMandal)
- LinkedIn: [nikitamandal03](https://linkedin.com/in/nikitamandal03)

## License

MIT License - see [LICENSE](LICENSE) for details.
