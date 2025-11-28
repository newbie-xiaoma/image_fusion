#include <iostream>
#include <filesystem>
#include <opencv2/opencv.hpp>
#include <vector>
#include <string>
#include "model_process.h"
#include "utils.h"

namespace fs = std::filesystem;

// 定义模型输入尺寸 (必须与 ATC 转换时一致)
const int MODEL_WIDTH = 640;
const int MODEL_HEIGHT = 480;

int main() {
    // 1. 初始化 ACL
    const char* aclConfigPath = "";
    CHECK_ACL_RET(aclInit(aclConfigPath));

    // 2. 初始化模型
    int deviceId = 0;
    ModelProcess modelProcess;
    // 请确保路径正确指向你的 .om 文件
    if (!modelProcess.Init("../model/fusionnetv2.om", deviceId)) {
        std::cerr << "Model Init Failed!" << std::endl;
        return -1;
    }

    // 3. 定义数据目录 (对应你的截图结构)
    std::string visDir = "../data/test_imgs/visible";
    std::string irDir = "../data/test_imgs/infrared";
    std::string saveDir = "../data/test_imgs/result";

    // 创建保存目录
    if (!fs::exists(saveDir)) {
        fs::create_directories(saveDir);
    }

    // 4. 遍历 visible 文件夹
    for (const auto& entry : fs::directory_iterator(visDir)) {
        std::string visFilename = entry.path().filename().string();
        std::string visPath = entry.path().string();
        std::string irPath = irDir + "/" + visFilename; // 假设文件名相同

        std::cout << "Processing: " << visFilename << std::endl;

        // --- Step 4.1: 读取图片 ---
        // Visible 读彩色 (BGR)，IR 读灰度
        cv::Mat visRaw = cv::imread(visPath, cv::IMREAD_COLOR);
        cv::Mat irRaw = cv::imread(irPath, cv::IMREAD_GRAYSCALE);

        if (visRaw.empty() || irRaw.empty()) {
            std::cerr << " [Skip] Image not found: " << irPath << std::endl;
            continue;
        }

        // --- Step 4.2: 尺寸调整 (Resize) ---
        // 为了送入模型，必须 resize 到 640x480
        // 注意：这里我们把原始的 Cb, Cr 也 resize 到这个尺寸，以便最后合并
        cv::Mat visResize, irResize;
        cv::resize(visRaw, visResize, cv::Size(MODEL_WIDTH, MODEL_HEIGHT));
        cv::resize(irRaw, irResize, cv::Size(MODEL_WIDTH, MODEL_HEIGHT));

        // --- Step 4.3: 颜色空间转换 (BGR -> YCrCb) ---
        // utils.py 里用了 RGB2YCbCr，OpenCV 对应的是 YCrCb
        cv::Mat ycrcbImg;
        cv::cvtColor(visResize, ycrcbImg, cv::COLOR_BGR2YCrCb);

        // 分离通道: channels[0]=Y, channels[1]=Cr, channels[2]=Cb
        std::vector<cv::Mat> channels;
        cv::split(ycrcbImg, channels);
        cv::Mat visY = channels[0];  // 取出 Y 通道用于融合
        cv::Mat visCr = channels[1]; // 保留 Cr (后面恢复颜色用)
        cv::Mat visCb = channels[2]; // 保留 Cb (后面恢复颜色用)

        // --- Step 4.4: 数据预处理 (归一化 & 转 Float32) ---
        // 模型输入: Vis_Y 和 IR
        cv::Mat visYFloat, irFloat;
        visY.convertTo(visYFloat, CV_32FC1, 1.0 / 255.0);
        irResize.convertTo(irFloat, CV_32FC1, 1.0 / 255.0);

        // --- Step 4.5: 执行推理 ---
        cv::Mat fusedYFloat;
        // modelProcess.Inference 内部负责把数据拷入 NPU 并拷回结果
        bool ret = modelProcess.Inference(visYFloat, irFloat, fusedYFloat);
        
        if (ret) {
            // --- Step 4.6: 后处理 (重组彩色图像) ---
            
            // 1. 反归一化 (Float32 -> Uint8)
            cv::Mat fusedYUint8;
            fusedYFloat.convertTo(fusedYUint8, CV_8UC1, 255.0);

            // 2. 通道合并 (Merge)
            // 用模型生成的 FusedY 替换掉原始的 VisY，保留原始的 Cr 和 Cb
            std::vector<cv::Mat> fusedChannels;
            fusedChannels.push_back(fusedYUint8); // Y (融合后)
            fusedChannels.push_back(visCr);       // Cr (原始)
            fusedChannels.push_back(visCb);       // Cb (原始)

            cv::Mat fusedYCrCb;
            cv::merge(fusedChannels, fusedYCrCb);

            // 3. 转回 BGR (YCrCb -> BGR)
            cv::Mat fusedResult;
            cv::cvtColor(fusedYCrCb, fusedResult, cv::COLOR_YCrCb2BGR);

            // --- Step 4.7: 保存结果 ---
            std::string savePath = saveDir + "/" + visFilename;
            cv::imwrite(savePath, fusedResult);
            // std::cout << " Saved to: " << savePath << std::endl;
        } else {
            std::cerr << " Inference failed for " << visFilename << std::endl;
        }
    }

    // 5. 释放资源
    modelProcess.Destroy();
    aclFinalize();
    std::cout << "All Done." << std::endl;
    return 0;
}