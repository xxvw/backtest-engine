#include "ml/onnx_inferencer.hpp"

#ifdef ONNXRUNTIME_AVAILABLE
#include <onnxruntime_cxx_api.h>
#include <stdexcept>
#include <string>
#include <vector>

struct OnnxInferencer::Impl {
    Ort::Env env;
    Ort::Session session;
    Ort::AllocatorWithDefaultOptions allocator;
    std::vector<std::string> input_names;
    std::vector<std::string> output_names;
    bool loaded = false;

    Impl(const std::string& model_path)
        : env(ORT_LOGGING_LEVEL_WARNING, "backtest"),
          session(env, model_path.c_str(), Ort::SessionOptions{}) {
        size_t n_in  = session.GetInputCount();
        size_t n_out = session.GetOutputCount();
        for (size_t i = 0; i < n_in; ++i) {
            auto name = session.GetInputNameAllocated(i, allocator);
            input_names.emplace_back(name.get());
        }
        for (size_t i = 0; i < n_out; ++i) {
            auto name = session.GetOutputNameAllocated(i, allocator);
            output_names.emplace_back(name.get());
        }
        loaded = true;
    }
};

OnnxInferencer::OnnxInferencer(const std::string& model_path) {
    try {
        impl_ = std::make_unique<Impl>(model_path);
    } catch (...) {
        impl_ = nullptr;
    }
}

OnnxInferencer::~OnnxInferencer() = default;

bool OnnxInferencer::is_loaded() const {
    return impl_ != nullptr && impl_->loaded;
}

std::vector<std::vector<float>> OnnxInferencer::run(
    const std::vector<std::vector<float>>& input) {
    if (!is_loaded()) return {};

    int64_t batch  = static_cast<int64_t>(input.size());
    int64_t feats  = batch > 0 ? static_cast<int64_t>(input[0].size()) : 0;
    std::vector<float> flat;
    flat.reserve(static_cast<size_t>(batch * feats));
    for (const auto& row : input)
        for (float v : row)
            flat.push_back(v);

    std::array<int64_t, 2> shape{batch, feats};
    auto mem_info = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
    auto input_tensor = Ort::Value::CreateTensor<float>(
        mem_info, flat.data(), flat.size(), shape.data(), shape.size());

    std::vector<const char*> in_names, out_names;
    for (const auto& s : impl_->input_names)  in_names.push_back(s.c_str());
    for (const auto& s : impl_->output_names) out_names.push_back(s.c_str());

    auto output_tensors = impl_->session.Run(
        Ort::RunOptions{nullptr}, in_names.data(), &input_tensor, 1,
        out_names.data(), out_names.size());

    std::vector<std::vector<float>> result;
    for (auto& tensor : output_tensors) {
        auto* data = tensor.GetTensorMutableData<float>();
        auto shape_info = tensor.GetTensorTypeAndShapeInfo();
        auto dims = shape_info.GetShape();
        size_t rows = static_cast<size_t>(dims[0]);
        size_t cols = dims.size() > 1 ? static_cast<size_t>(dims[1]) : 1;
        for (size_t r = 0; r < rows; ++r) {
            std::vector<float> row(data + r * cols, data + (r + 1) * cols);
            result.push_back(std::move(row));
        }
    }
    return result;
}

#else // ONNXRUNTIME_AVAILABLE not defined

struct OnnxInferencer::Impl {
    bool loaded = false;
};

OnnxInferencer::OnnxInferencer(const std::string& /*model_path*/) {
    impl_ = std::make_unique<Impl>();
}

OnnxInferencer::~OnnxInferencer() = default;

bool OnnxInferencer::is_loaded() const { return false; }

std::vector<std::vector<float>> OnnxInferencer::run(
    const std::vector<std::vector<float>>& /*input*/) {
    return {};
}

#endif // ONNXRUNTIME_AVAILABLE
