# SceneReasoning.msg
# Custom message for vision-language model scene understanding

# ========== TIMESTAMP ==========
std_msgs/Header header

# CONTAINS: 
#   - timestamp (when was this created?)
#   - frame_id (which camera/sensor?)
# WHY: Know WHEN this reasoning happened
# EXAMPLE: header.stamp = "2025-02-10 14:32:15"

# ========== VLM OUTPUT ==========
string description
# What the VLM "sees" in natural language
# TYPE: string (text)
# EXAMPLE: "Pedestrian approaching crosswalk while looking at phone. Traffic light is green but pedestrian appears distracted."
# WHY: Human-readable scene understanding

string safety_level
# How risky is this situation?
# TYPE: string
# VALUES: "LOW", "MEDIUM", or "HIGH"
# EXAMPLE: "HIGH" (pedestrian might walk into traffic)
# WHY: Quick risk classification for motion planner

# ========== CONTEXT ==========
string[] detected_objects
# What objects did YOLO find? (context for reasoning)
# TYPE: array of strings (list of text)
# SYNTAX: [] means "list" or "array"
# EXAMPLE: ["person", "car", "traffic_light"]
# WHY: Connect VLM reasoning back to detections

# ========== CONFIDENCE ==========
float32 confidence
# How sure is the VLM about its reasoning?
# TYPE: float32 (decimal number, 32-bit precision)
# RANGE: 0.0 (not confident) to 1.0 (very confident)
# EXAMPLE: 0.87 (87% confident)
# WHY: Don't trust low-confidence reasoning

# ========== ACTIONS ==========
string[] recommended_actions
# What should the robot do?
# TYPE: array of strings
# EXAMPLE: ["reduce_speed", "monitor_pedestrian", "prepare_emergency_brake"]
# WHY: Actionable commands for motion planner

# ========== PERFORMANCE ==========
float32 processing_time_ms
# How long did VLM take to reason?
# TYPE: float32
# UNITS: milliseconds (1000ms = 1 second)
# EXAMPLE: 523.4 (VLM took 0.5 seconds to think)
# WHY: Performance monitoring for edge deployment