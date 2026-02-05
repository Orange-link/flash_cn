#pragma once
/**
 * @file flash_exapi.h
 * @brief 多设备Flash操作管理接口
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2025-12-29
 *
 * @details 该头文件定义了多设备Flash操作的接口和数据结构，
 *          支持硬件抽象层的注册和管理。
 *
 * 修改历史:
 * - 2025-12-29 王洲洋 初版创建
 */

#ifndef FLASH_EXAPI_H
#define FLASH_EXAPI_H

#include <stdint.h>
#include <stdbool.h>
#include "flash_config.h"

/* ============================================================================
 * 宏定义
 * ============================================================================ */

/**
 * @brief 最大支持的存储设备数量
 */
#ifndef PARAMETER_NVRAM_COUNT
#define PARAMETER_NVRAM_COUNT 8
#endif

/* ============================================================================
 * 数据类型定义
 * ============================================================================ */

/**
 * @brief Flash操作状态枚举
 */
typedef enum {
    FLASH_COMPLETE = 0,                    /**< 操作完成 */
    FLASH_BUSY,                            /**< 设备忙 */
    FLASH_ERROR_PG,                        /**< 编程错误 */
    FLASH_ERROR_WRP,                       /**< 写保护错误 */
    FLASH_ERROR_READ,                      /**< 读取错误 */
    FLASH_TIMEOUT,                         /**< 操作超时 */
    FLASH_ERROR_OPERATION,                 /**< 操作错误 */
    FLASH_ERROR_NOT_INITIALIZED,           /**< 未初始化 */
    FLASH_ERROR_INVALID_PARAM,             /**< 无效参数 */
    FLASH_ERROR_DEVICE_NOT_FOUND,          /**< 设备未找到 */
    FLASH_ERROR_DEVICE_ALREADY_REGISTERED, /**< 设备已注册 */
    FLASH_ERROR_DEVICE_TABLE_FULL          /**< 设备表已满 */
} FLASH_Status;

/**
 * @brief Flash初始化函数指针类型
 */
typedef FLASH_Status(*FlashEx_InitFunc_t)(void* user_data);

/**
 * @brief Flash反初始化函数指针类型
 */
typedef void (*FlashEx_DeinitFunc_t)(void* user_data);

/**
 * @brief Flash擦除函数指针类型
 */
typedef FLASH_Status(*FlashEx_EraseFunc_t)(uint32_t addr, uint32_t size, void* user_data);

/**
 * @brief Flash写入函数指针类型
 */
typedef FLASH_Status(*FlashEx_WriteFunc_t)(uint32_t addr, const void* data, uint32_t size, void* user_data);

/**
 * @brief Flash读取函数指针类型
 */
typedef FLASH_Status(*FlashEx_ReadFunc_t)(uint32_t addr, void* buffer, uint32_t size, void* user_data);

/**
 * @brief 获取系统时间戳函数指针类型
 */
typedef uint32_t(*FlashEx_GetTickFunc_t)(void);

/**
 * @brief 检查紧急状态函数指针类型
 */
typedef uint8_t(*FlashEx_CheckEmergencyFunc_t)(void* user_data);

/**
 * @brief 日志输出函数指针类型
 */
typedef void (*FlashEx_LogOutputFunc_t)(uint8_t level, const char* message, void* user_data);

/**
 * @brief Flash操作集结构体
 */
typedef struct {
    uint8_t ID;                           /**< 设备ID 用于内部注册的位置和与存储结构体的内联标识 */
    FlashEx_InitFunc_t Init;              /**< 初始化函数 */
    FlashEx_DeinitFunc_t Deinit;          /**< 反初始化函数 */
    FlashEx_EraseFunc_t Erase;            /**< 擦除函数 */
    FlashEx_WriteFunc_t Write;            /**< 写入函数 */
    FlashEx_ReadFunc_t Read;              /**< 读取函数 */
    FlashEx_GetTickFunc_t GetTick;        /**< 获取时间戳函数 */
    FlashEx_CheckEmergencyFunc_t CheckEmergency; /**< 检查紧急状态函数 */
    FlashEx_LogOutputFunc_t LogOutput;    /**< 日志输出函数 */
    void* user_data;                      /**< 用户数据指针 */
} FlashEx_Operations_t;

/* ============================================================================
 * 函数声明
 * ============================================================================ */

/**
 * @brief 注册设备操作集到设备表
 * @param[in] ops 要注册的操作集指针
 * @return FLASH_Status 注册结果
 */
FLASH_Status FlashEx_RegisterDevice(const FlashEx_Operations_t* ops);

/**
 * @brief 根据设备ID注销设备操作集
 * @param[in] id 设备ID
 * @return FLASH_Status 注销结果
 */
FLASH_Status FlashEx_UnregisterDevice(uint8_t id);

/**
 * @brief 根据设备ID获取操作集
 * @param[in] id 设备ID
 * @return const FlashEx_Operations_t* 操作集指针，NULL表示未找到
 */
const FlashEx_Operations_t* FlashEx_GetDeviceOperations(uint8_t id);

/**
 * @brief 执行设备擦除操作
 * @param[in] id 设备ID
 * @param[in] addr 起始地址
 * @param[in] size 擦除大小
 * @return FLASH_Status 操作结果
 */
FLASH_Status FlashEx_EraseDevice(uint8_t id, uint32_t addr, uint32_t size);

/**
 * @brief 执行设备写入操作
 * @param[in] id 设备ID
 * @param[in] addr 目标地址
 * @param[in] data 数据指针
 * @param[in] size 数据大小
 * @return FLASH_Status 操作结果
 */
FLASH_Status FlashEx_WriteDevice(uint8_t id, uint32_t addr, const void* data, uint32_t size);

/**
 * @brief 执行设备读取操作
 * @param[in] id 设备ID
 * @param[in] addr 源地址
 * @param[in] buffer 缓冲区指针
 * @param[in] size 读取大小
 * @return FLASH_Status 操作结果
 */
FLASH_Status FlashEx_ReadDevice(uint8_t id, uint32_t addr, void* buffer, uint32_t size);


#endif /* FLASH_EXAPI_H */