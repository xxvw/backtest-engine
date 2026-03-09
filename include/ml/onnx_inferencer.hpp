#pragma once

#include <memory>
#include <string>
#include <vector>

class OnnxInferencer {
public:
    explicit OnnxInferencer(const std::string& model_path);
    ~OnnxInferencer();

    std::vector<std::vector<float>> run(
        const std::vector<std::vector<float>>& input);

    bool is_loaded() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
