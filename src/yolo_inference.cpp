#include "perceptos/yolo_inference.hpp"
#include <algorithm>
#include <numeric>
#include <iostream>

namespace perceptos {

YOLOInference::YOLOInference(
    const std::string& model_path,
    float conf_threshold,
    float nms_threshold,
    int input_size
) : env_(ORT_LOGGING_LEVEL_WARNING, "yolo_inference"),
    input_size_(input_size),
    conf_threshold_(conf_threshold),
    nms_threshold_(nms_threshold)
{
    session_options_.SetIntraOpNumThreads(4);
    session_options_.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);

    try {
        session_ = std::make_unique<Ort::Session>(env_, model_path.c_str(), session_options_);
        std::cout << "[YOLO] Model loaded: " << model_path << std::endl;
    } catch (const Ort::Exception& e) {
        std::cerr << "[YOLO] Error: " << e.what() << std::endl;
        throw;
    }
}

std::vector<Detection> YOLOInference::detect(const cv::Mat& image) {
    if (image.empty()) return {};

    std::vector<float> input_tensor(1 * 3 * input_size_ * input_size_);
    float scale = preprocess(image, input_tensor);

    std::vector<int64_t> input_shape = {1, 3, input_size_, input_size_};
    auto memory_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    
    Ort::Value input_tensor_ort = Ort::Value::CreateTensor<float>(
        memory_info, input_tensor.data(), input_tensor.size(),
        input_shape.data(), input_shape.size()
    );

    auto input_name = session_->GetInputNameAllocated(0, allocator_);
    auto output_name = session_->GetOutputNameAllocated(0, allocator_);
    const char* input_names[] = {input_name.get()};
    const char* output_names[] = {output_name.get()};

    auto output_tensors = session_->Run(
        Ort::RunOptions{nullptr}, input_names, &input_tensor_ort, 1, output_names, 1
    );

    float* output_data = output_tensors[0].GetTensorMutableData<float>();
    auto output_shape = output_tensors[0].GetTensorTypeAndShapeInfo().GetShape();

    return postprocess(output_data, output_shape, scale);
}

float YOLOInference::preprocess(const cv::Mat& image, std::vector<float>& input_tensor) {
    int img_h = image.rows;
    int img_w = image.cols;
    float scale = std::min(
        static_cast<float>(input_size_) / img_w,
        static_cast<float>(input_size_) / img_h
    );

    int new_w = static_cast<int>(img_w * scale);
    int new_h = static_cast<int>(img_h * scale);

    cv::Mat resized;
    cv::resize(image, resized, cv::Size(new_w, new_h));

    cv::Mat padded = cv::Mat::zeros(input_size_, input_size_, CV_8UC3);
    int pad_w = (input_size_ - new_w) / 2;
    int pad_h = (input_size_ - new_h) / 2;
    resized.copyTo(padded(cv::Rect(pad_w, pad_h, new_w, new_h)));

    cv::Mat rgb;
    cv::cvtColor(padded, rgb, cv::COLOR_BGR2RGB);

    for (int c = 0; c < 3; ++c) {
        for (int h = 0; h < input_size_; ++h) {
            for (int w = 0; w < input_size_; ++w) {
                input_tensor[c * input_size_ * input_size_ + h * input_size_ + w] =
                    rgb.at<cv::Vec3b>(h, w)[c] / 255.0f;
            }
        }
    }

    return scale;
}

std::vector<Detection> YOLOInference::postprocess(
    const float* output,
    const std::vector<int64_t>& output_shape,
    float scale
) {
    int num_detections = static_cast<int>(output_shape[2]);
    int num_classes = static_cast<int>(output_shape[1]) - 4;

    std::vector<cv::Rect> boxes;
    std::vector<float> confidences;
    std::vector<int> class_ids;

    for (int i = 0; i < num_detections; ++i) {
        float max_score = 0.0f;
        int max_class_id = -1;
        
        for (int c = 0; c < num_classes; ++c) {
            float score = output[(c + 4) * num_detections + i];
            if (score > max_score) {
                max_score = score;
                max_class_id = c;
            }
        }

        if (max_score < conf_threshold_) continue;

        float x_center = output[0 * num_detections + i];
        float y_center = output[1 * num_detections + i];
        float width = output[2 * num_detections + i];
        float height = output[3 * num_detections + i];

        int x = static_cast<int>((x_center - width / 2.0f) / scale);
        int y = static_cast<int>((y_center - height / 2.0f) / scale);
        int w = static_cast<int>(width / scale);
        int h = static_cast<int>(height / scale);

        boxes.push_back(cv::Rect(x, y, w, h));
        confidences.push_back(max_score);
        class_ids.push_back(max_class_id);
    }

    std::vector<int> indices = nonMaximumSuppression(boxes, confidences, nms_threshold_);

    std::vector<Detection> detections;
    for (int idx : indices) {
        Detection det;
        det.class_id = class_ids[idx];
        det.class_name = (class_ids[idx] < class_names_.size()) ? class_names_[class_ids[idx]] : "unknown";
        det.confidence = confidences[idx];
        det.bbox = boxes[idx];
        detections.push_back(det);
    }

    return detections;
}

std::vector<int> YOLOInference::nonMaximumSuppression(
    const std::vector<cv::Rect>& boxes,
    const std::vector<float>& scores,
    float threshold
) {
    std::vector<int> indices(boxes.size());
    std::iota(indices.begin(), indices.end(), 0);
    std::sort(indices.begin(), indices.end(), [&scores](int i1, int i2) {
        return scores[i1] > scores[i2];
    });

    std::vector<int> keep;
    std::vector<bool> suppressed(boxes.size(), false);

    for (size_t i = 0; i < indices.size(); ++i) {
        int idx = indices[i];
        if (suppressed[idx]) continue;
        keep.push_back(idx);
        for (size_t j = i + 1; j < indices.size(); ++j) {
            int idx2 = indices[j];
            if (suppressed[idx2]) continue;
            float iou = calculateIoU(boxes[idx], boxes[idx2]);
            if (iou > threshold) {
                suppressed[idx2] = true;
            }
        }
    }

    return keep;
}

float YOLOInference::calculateIoU(const cv::Rect& box1, const cv::Rect& box2) {
    int x1 = std::max(box1.x, box2.x);
    int y1 = std::max(box1.y, box2.y);
    int x2 = std::min(box1.x + box1.width, box2.x + box2.width);
    int y2 = std::min(box1.y + box1.height, box2.y + box2.height);

    int intersection = std::max(0, x2 - x1) * std::max(0, y2 - y1);
    int union_area = box1.area() + box2.area() - intersection;

    return (union_area > 0) ? static_cast<float>(intersection) / union_area : 0.0f;
}

} // namespace perceptos