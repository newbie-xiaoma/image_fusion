cmake_minimum_required(VERSION 3.16)
project(ImageFusionAscend)

# --- 修正点: 保持 C++17 标准 (与参考一致) ---
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# --- 1. 查找依赖包 ---
# 图像融合主要依赖 OpenCV 进行图片读取和预处理
find_package(OpenCV REQUIRED)

# 如果你的融合算法涉及复杂矩阵运算，可以保留 Eigen3，否则可以注释掉
# find_package(Eigen3 REQUIRED)

# --- 2. 查找昇腾 ACL 库 (保持原样) ---
set(ASCEND_TOOLKIT_PATH /usr/local/Ascend/ascend-toolkit/latest)
set(ASCEND_INCLUDE_DIR ${ASCEND_TOOLKIT_PATH}/runtime/include)
set(ASCEND_LIB_DIR ${ASCEND_TOOLKIT_PATH}/runtime/lib64/stub)

message(STATUS "Using Ascend Path: ${ASCEND_TOOLKIT_PATH}")

# 查找 libascendcl.so
find_library(ACL_LIB ascendcl PATHS ${ASCEND_LIB_DIR} NO_DEFAULT_PATH)
if(NOT ACL_LIB)
    message(FATAL_ERROR "Ascend ACL library (ascendcl) not found at ${ASCEND_LIB_DIR}")
endif()
message(STATUS "Found Ascend ACL library: ${ACL_LIB}")

# --- 3. 定义源文件列表 (根据你的 tree 结构修改) ---
# 你的项目结构比较简单，通常都在 src 下，或者有简单的子文件夹
file(GLOB SRC_FILES src/*.cpp)
# 如果 src 下还有子文件夹（例如 src/process/），可以取消下面这行的注释
# file(GLOB_RECURSE SRC_FILES src/*.cpp)

# --- 4. 定义包含目录 ---
# 你的头文件在 include 文件夹
set(PROJECT_INCLUDES ${PROJECT_SOURCE_DIR}/include)

# --- 5. 添加可执行文件 ---
add_executable(fusion_app
    ${SRC_FILES}
)

# --- 6. 设置目标包含目录 ---
target_include_directories(fusion_app PRIVATE
    ${PROJECT_INCLUDES}       # 本地 include
    ${OpenCV_INCLUDE_DIRS}    # OpenCV 头文件
    ${ASCEND_INCLUDE_DIR}     # Ascend ACL 头文件
    # ${EIGEN3_INCLUDE_DIR}   # 如果用到 Eigen
)

# --- 7. 链接依赖库 ---
target_link_libraries(fusion_app PRIVATE
    ${OpenCV_LIBS}
    ${ACL_LIB}
    pthread         # 昇腾多线程依赖
    dl              # 动态链接依赖
    stdc++fs        # C++17 filesystem 支持 (遍历文件夹用)
    # Eigen3::Eigen # 如果用到 Eigen
)

# --- 8. 设置可执行文件输出目录 ---
# 编译生成的可执行文件会自动放入 run 文件夹，方便调用 run.sh
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/run)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${EXECUTABLE_OUTPUT_PATH})