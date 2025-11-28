#pragma once
#include <iostream>
#include "acl/acl.h"

// 1. 用于 bool 函数的宏 (出错返回 false)
// 适用于 model_process.cpp 中的函数
#define CHECK_ACL(x) \
    do { \
        aclError __ret = x; \
        if (__ret != ACL_ERROR_NONE) { \
            std::cerr << __FILE__ << ":" << __LINE__ << " ACL Error code: " << __ret << std::endl; \
            return false; \
        } \
    } while (0)

// 2. 用于 int 函数 (如 main) 的宏 (出错返回 -1)
// 适用于 main.cpp
#define CHECK_ACL_RET(x) \
    do { \
        aclError __ret = x; \
        if (__ret != ACL_ERROR_NONE) { \
            std::cerr << __FILE__ << ":" << __LINE__ << " ACL Error code: " << __ret << std::endl; \
            return -1; \
        } \
    } while (0)