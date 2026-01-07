/**
 * @file flash_comprehensive_nano.h
 * @brief Flash存储管理库 - 头文件
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2025-12-29
 *
 * @details 该头文件定义了Flash存储管理库的数据结构和函数声明，
 *          提供设备注册、初始化和高级存储操作的接口。
 *
 * 修改历史:
 * - 2025-12-29 王洲洋 初版创建
 * - 2026-01-07 添加高级存储操作接口
 */

#pragma once

#ifndef FLASH_CN_H
#define FLASH_CN_H

/* ============================================================================
 * 头文件包含
 * ============================================================================ */

#include "flash_config.h"
#include "flash_exapi.h"
#include "flash_partition.h"

/* ============================================================================
 * 数据结构定义
 * ============================================================================ */

/**
 * @brief Flash初始化状态结构
 */
typedef struct {
    bool is_initialized;        /**< 初始化标志 */
    uint32_t table_source;      /**< 分区表源地址 */
    uint32_t loaded_count;      /**< 成功加载的设备数量 */
} Flash_InitStatus_t;

/**
 * @brief 分区表初始化结果枚举
 */
typedef enum {
    FLASH_INIT_SUCCESS = 0,         /**< 初始化成功 */
    FLASH_INIT_ERROR_INVALID_MODE,  /**< 无效的初始化模式 */
    FLASH_INIT_ERROR_READ_FAILED,   /**< 读取失败 */
    FLASH_INIT_ERROR_COPY_FAILED,   /**< 拷贝失败 */
    FLASH_INIT_ERROR_NO_VALID_TABLE /**< 没有有效的分区表 */
} Flash_InitResult_t;

/**
 * @brief 存储介质类型枚举
 */
typedef enum {
    STORAGE_TYPE_FLASH = 0,    /**< FLASH存储：写入前需要擦除 */
    STORAGE_TYPE_EEPROM,       /**< EEPROM存储：可直接写入 */
    STORAGE_TYPE_FRAM,         /**< FRAM存储：可直接写入，无限擦写次数 */
    STORAGE_TYPE_MAX
} StorageType_t;

/* ============================================================================
 * 函数声明
 * ============================================================================ */

/* 初始化相关函数 */
#if defined(BOOT_MODE_ARG)
/**
 * @brief ARG模式初始化：从用户传入的分区表数组初始化
 * @param[in] user_tables 用户提供的分区表数组指针
 * @param[in] table_count 分区表数量
 * @return Flash_InitResult_t 初始化结果
 */
Flash_InitResult_t Flash_Init_Advanced(const PartitionTable_t* user_tables,
    uint32_t table_count);

#elif defined(BOOT_MODE_RECOVERY)
/**
 * @brief RECOVERY模式初始化：从Flash固定地址读取分区表
 * @return Flash_InitResult_t 初始化结果
 */
Flash_InitResult_t Flash_Init_Advanced(void);
#endif

/**
 * @brief 获取初始化状态
 * @return const Flash_InitStatus_t* 初始化状态指针
 */
const Flash_InitStatus_t* Flash_GetInitStatus(void);

/**
 * @brief 自动注册Flash操作函数：传入Flash操作结构体数组，自动完成注册
 * @param[in] operations Flash操作结构体数组
 * @param[in] op_count 操作结构体数量
 * @return Flash_InitResult_t 初始化结果
 */
Flash_InitResult_t Flash_AutoInit(const FlashEx_Operations_t* operations, uint32_t op_count);

/**
 * @brief 注册单个Flash操作函数
 * @param[in] ops Flash操作结构体指针
 * @return Flash_InitResult_t 初始化结果
 */
Flash_InitResult_t Flash_RegisterFlashOperations(const FlashEx_Operations_t* ops);

/**
 * @brief 获取指定设备的存储器类型
 * @param[in] device_id 设备ID
 * @return StorageType_t 存储器类型，失败返回STORAGE_TYPE_MAX
 */
StorageType_t Flash_GetStorageType(uint8_t device_id);

/**
 * @brief 获取指定设备的扇区大小
 * @param[in] device_id 设备ID
 * @return uint32_t 扇区大小，失败返回0
 */
uint32_t Flash_GetSectorSize(uint8_t device_id);

/**
 * @brief 高级数据写入函数（自动从分区表获取存储类型）
 * @param[in] device_id 设备ID
 * @param[in] addr 目标地址
 * @param[in] data 数据指针
 * @param[in] size 数据大小
 * @return FLASH_Status 操作结果
 */
FLASH_Status FlashCN_WriteData(uint8_t device_id, uint32_t addr,
    const void* data, uint32_t size);

/**
 * @brief 高级数据擦除函数（自动从分区表获取存储类型）
 * @param[in] device_id 设备ID
 * @param[in] addr 起始地址
 * @param[in] size 擦除大小
 * @return FLASH_Status 操作结果
 */
FLASH_Status FlashCN_EraseData(uint8_t device_id, uint32_t addr, uint32_t size);

#endif 
