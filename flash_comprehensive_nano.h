#pragma once
/**
 * 文件名称: flash_advance.h
 * 作者: 王洲洋
 * 邮箱: Wzy503127902@163.com
 * 创建日期: 2025-12-29
 * 文件描述:falsh库的数据结构定义及函数声明
 * 版本号:	V1.0
 * 修改历史:
 * - 2025-12-29 王洲洋 初版
 */
#ifndef FLASH_ADVANCE_H
#define FLASH_ADVANCE_H
 /*********************************************************************
 * 头文件
 **********************************************************************/
#include "flash_config.h"
#include "flash_exapi.h"
#include "flash_partition.h"

 /*********************************************************************
 * 数据结构定义
 **********************************************************************/
 /**
  * @brief Flash初始化状态结构
  */
typedef struct {
    bool is_initialized;
    uint32_t table_source;
    uint32_t loaded_count;
} Flash_InitStatus_t;
 /**
  * @brief 分区表初始化结果
  */
typedef enum {
    FLASH_INIT_SUCCESS = 0,
    FLASH_INIT_ERROR_INVALID_MODE,
    FLASH_INIT_ERROR_READ_FAILED,
    FLASH_INIT_ERROR_COPY_FAILED,
    FLASH_INIT_ERROR_NO_VALID_TABLE
} Flash_InitResult_t;

/* 条件编译的函数声明 */
#if defined(BOOT_MODE_ARG)

/**
 * @brief ARG模式初始化：从用户传入的分区表数组初始化
 * @param user_tables 用户提供的分区表数组指针
 * @param table_count 分区表数量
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
#else
#endif
/**
 * @brief 获取初始化状态
 * @return const Flash_InitStatus_t* 初始化状态指针
 */
const Flash_InitStatus_t* Flash_GetInitStatus(void);

#endif
