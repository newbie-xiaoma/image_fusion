#pragma once
#include <string>
#include <vector>
#include <opencv2/opencv.hpp>
#include "acl/acl.h"

class ModelProcess {
public:
    ModelProcess();
    ~ModelProcess();

    // 1. 初始化资源：加载模型
    bool Init(const std::string& modelPath, int deviceId);

    // 2. 执行推理：传入 Vis 和 Ir 图像，返回融合结果
    // 注意：这里传入的 Mat 应该是已经 resize 好的 640x480 单通道 float32 图像
    bool Inference(const cv::Mat& visImg, const cv::Mat& irImg, cv::Mat& resultImg);

    // 3. 释放资源
    void Destroy();

private:
    // 内部辅助函数：准备输入输出 Dataset
    bool CreateInputDataset(const cv::Mat& visImg, const cv::Mat& irImg);
    bool CreateOutputDataset();

private:
    int32_t deviceId_;
    uint32_t modelId_;
    aclmdlDesc* modelDesc_;
    aclmdlDataset* inputDataset_;
    aclmdlDataset* outputDataset_;
    
    // 用于记录模型所需的输入大小（字节）
    size_t modelInputSize_; 
    // 用于记录模型输出大小（字节）
    size_t modelOutputSize_;
};