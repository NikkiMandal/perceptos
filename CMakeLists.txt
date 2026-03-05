# CMakeLists.txt for PerceptOS
# Builds C++ YOLO detection node for ROS2
# Links: OpenCV, ONNX Runtime, ROS2 libraries
cmake_minimum_required(VERSION 3.8)
project(perceptos)

#Name of our project
# MUST MATCH: The name in package.xml (<name>perceptos</name>)
# WHY: ROS2 uses this to identify our package

# ========================================
# C++ STANDARD
# ========================================

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()
# Turn on helpful warnings when compiling
# -Wall = Warn about all common problems
# -Wextra = Even more warnings
# -Wpedantic = Follow C++ rules strictly
# ANALOGY: Like spell-check in Word that underlines mistakes
# Set C++ standard

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ========================================
# FIND ROS2 PACKAGES
# ========================================
find_package(ament_cmake REQUIRED)
# Find the ROS2 CMake build tools
# REQUIRED = If not found, stop with error
# WHY: We need ROS2's build system

find_package(ament_cmake_python REQUIRED)
# Find ROS2's Python support
# WHY: We have Python VLM node too

find_package(rclcpp REQUIRED)
# Find ROS2 C++ library
# WHAT IT DOES: Lets us write C++ ROS2 nodes
# ANALOGY: Like importing a library in Python

find_package(rclpy REQUIRED)
# Find ROS2 Python library
# WHY: Our VLM node is Python

find_package(std_msgs REQUIRED)
# Find standard message types
# CONTAINS: String, Int32, Float64, Bool, etc.

find_package(sensor_msgs REQUIRED)
# Find sensor message types
# CONTAINS: Image, CameraInfo, PointCloud, etc.

find_package(vision_msgs REQUIRED)
# Find vision message types
# CONTAINS: Detection2D, BoundingBox, etc.

find_package(geometry_msgs REQUIRED)
# Find geometry message types
# CONTAINS: Point, Pose, Transform, etc.

find_package(cv_bridge REQUIRED)
# Find the ROS↔OpenCV translator
# WHY: Convert sensor_msgs::Image to cv::Mat

find_package(image_transport REQUIRED)
# Find image compression library
# WHY: Efficiently send images between nodes

find_package(rosidl_default_generators REQUIRED)
# Find tool to generate custom messages
# WHY: We're making SceneReasoning.msg

# ========================================
# FIND EXTERNAL LIBRARIES   
# ========================================
find_package(OpenCV REQUIRED)
# Find OpenCV library
# WHY: For image processing and visualization

include_directories(${OpenCV_INCLUDE_DIRS})
# Tell compiler where OpenCV header files are
# ANALOGY: Like telling GPS where a building is
# HEADERS: .hpp files that declare functions

# Find ONNX Runtime (for YOLO inference)

# METHOD 1: Try finding system-installed ONNX Runtime
find_package(onnxruntime QUIET)
# QUIET = Don't error if not found, just continue

if(NOT onnxruntime_FOUND)
  # METHOD 2: Manual path (if you downloaded yourself)
  message(STATUS "ONNX Runtime not found in system, using manual path")
  
  set(ONNXRUNTIME_ROOT_PATH "/usr/local" CACHE PATH "ONNX Runtime root directory")
  # Default location where ONNX Runtime might be
  # CACHE PATH = User can override this location
  
  set(ONNXRUNTIME_INCLUDE_DIRS "${ONNXRUNTIME_ROOT_PATH}/include/onnxruntime")
  # Where .hpp header files are
  
  set(ONNXRUNTIME_LIB_DIRS "${ONNXRUNTIME_ROOT_PATH}/lib")
  # Where .so library files are
  
  find_library(ONNXRUNTIME_LIBRARY
    NAMES onnxruntime
    PATHS ${ONNXRUNTIME_LIB_DIRS}
  )
  #Search for libonnxruntime.so file
endif()

include_directories(${ONNXRUNTIME_INCLUDE_DIRS})
# Tell compiler where ONNX Runtime headers are

link_directories(${ONNXRUNTIME_LIB_DIRS})
# Tell linker where ONNX Runtime libraries are
# LINKER: Program that connects compiled code to libraries

# ========================================
# INCLUDE DIRECTORIES
# ========================================
include_directories(
  include
  ${rclcpp_INCLUDE_DIRS}
  ${rclpy_INCLUDE_DIRS}
  ${std_msgs_INCLUDE_DIRS}
  ${sensor_msgs_INCLUDE_DIRS}
  ${vision_msgs_INCLUDE_DIRS}
  ${geometry_msgs_INCLUDE_DIRS}
  ${cv_bridge_INCLUDE_DIRS}
)

# ========================================
# GENERATE CUSTOM MESSAGES
# ========================================
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/SceneReasoning.msg"
  DEPENDENCIES std_msgs sensor_msgs vision_msgs geometry_msgs
)
# Generate C++ and Python code from SceneReasoning.msg
# WHAT IT DOES: Creates classes we can use in code
# INPUT: msg/SceneReasoning.msg (text file)
# OUTPUT: C++ classes, Python classes
# DEPENDENCIES: Our message uses std_msgs and geometry_msgs types

# ========================================
# BUILD C++ EXECUTABLES
# ========================================

# YOLO Detection Node
add_executable(yolo_detector
  src/yolo_detector_node.cpp
  src/yolo_inference.cpp
)
# Create a program called "yolo_detector"
# INPUTS: Two .cpp files
# OUTPUT: Executable program you can run
# ANALOGY: Like compiling Java files into a .jar

ament_target_dependencies(yolo_detector
  rclcpp
  std_msgs
  sensor_msgs
  vision_msgs
  cv_bridge
  image_transport
)
# Tell yolo_detector it needs these ROS2 libraries
# WHAT IT DOES: Links ROS2 libraries to our executable
# WHY: Our code uses rclcpp::Node, sensor_msgs::Image, etc.

target_link_libraries(yolo_detector
  ${OpenCV_LIBS}
  ${ONNXRUNTIME_LIBRARY}
)
# Link OpenCV and ONNX Runtime to our executable
# WHAT IT DOES: Connects our code to external libraries
# WHY: Our code calls cv::Mat, Ort::Session, etc.
# ANALOGY: Like plugging in power cord to use electricity

# ========================================
# INSTALL TARGETS
# ========================================

install(TARGETS
  yolo_detector
  DESTINATION lib/${PROJECT_NAME}
)
# After building, copy yolo_detector to system location
# WHERE: ~/.../install/perceptos/lib/perceptos/yolo_detector
# WHY: So you can run it with "ros2 run perceptos yolo_detector"

# ========================================
# INSTALL PYTHON SCRIPTS
# ========================================

install(PROGRAMS
  src/vlm_reasoning_node.py
  DESTINATION lib/${PROJECT_NAME}
)
# Copy Python script to system location
# PROGRAMS = Make it executable (like chmod +x)
# WHY: So you can run it with "ros2 run perceptos vlm_reasoning_node"

# ========================================
# INSTALL DIRECTORIES
# ========================================

install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}
)
# Copy entire "launch" folder to system
# CONTAINS: .launch.py files (start multiple nodes at once)
# WHERE: ~/.../install/perceptos/share/perceptos/launch/

install(DIRECTORY
  config
  DESTINATION share/${PROJECT_NAME}
)
# Copy "config" folder (parameters, settings)
# CONTAINS: params.yaml, rviz configs

install(DIRECTORY
  models
  DESTINATION share/${PROJECT_NAME}
)
# Copy "models" folder (YOLO .onnx files)
# NOTE: Large files (.onnx) shouldn't be in Git
#       Download separately and place here

# ========================================
# TESTING (OPTIONAL)
# ========================================

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()
# If testing is enabled, run code quality checks

ament_package()
