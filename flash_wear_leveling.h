#pragma once
/**
 * @file flash_wear_leveling.h
 * @brief Flash磨损均衡模块头文件
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2026-01-07
 *
 * @details Flash磨损均衡模块，提供均匀分布擦写操作以延长Flash寿命。
 *
 * 修改历史:
 * - 2026-01-07 王洲洋 初版创建
 */

#ifndef FLASH_WEAR_LEVELING_H
#define FLASH_WEAR_LEVELING_H

#ifdef ENABLE_WEAR_LEVELING

#include <stdint.h>
#include <stdbool.h>
#include "flash_config.h"

/* ============================================================================
 * 宏定义
 * ============================================================================ */

/**
 * @brief 磨损均衡块大小 (字节)
 */
#define WEAR_LEVELING_BLOCK_SIZE     4096U

/**
 * @brief 最大支持的块数量
 */
#define WEAR_LEVELING_MAX_BLOCKS     1024U

/**
 * @brief 最大擦除计数阈值
 */
#define WEAR_LEVELING_MAX_ERASE_COUNT 100000U

/* ============================================================================
 * 数据类型定义
 * ============================================================================ */

/**
 * @brief 磨损均衡状态码枚举
 */
typedef enum {
    WEAR_LEVELING_SUCCESS = 0,              /**< 操作成功 */
    WEAR_LEVELING_ERROR_INVALID_PARAM,      /**< 参数错误 */
    WEAR_LEVELING_ERROR_NOT_INITIALIZED,    /**< 未初始化 */
    WEAR_LEVELING_ERROR_BLOCK_NOT_FOUND,    /**< 块未找到 */
    WEAR_LEVELING_ERROR_OUT_OF_MEMORY,      /**< 内存不足 */
    WEAR_LEVELING_ERROR_INVALID_BLOCK_SIZE, /**< 块大小无效 */
    WEAR_LEVELING_ERROR_MAX_ERASE_EXCEEDED  /**< 超过最大擦除次数 */
} WearLevelingStatus_t;

/**
 * @brief 块信息结构体
 */
typedef struct {
    uint32_t erase_count;    /**< 擦除计数 */
    uint32_t last_access;    /**< 最后访问时间戳 */
    bool is_bad;            /**< 是否为坏块 */
} WearLevelingBlockInfo_t;

/**
 * @brief 磨损均衡配置结构体
 */
typedef struct {
    uint32_t block_size;        /**< 块大小 */
    uint32_t total_blocks;      /**< 总块数 */
    uint32_t start_address;     /**< 起始地址 */
    // 注意：device_id不再需要作为配置参数，在函数调用时指定
} WearLevelingConfig_t;

/* ============================================================================
 * 函数声明
 * ============================================================================ */

/**
 * @brief 初始化磨损均衡模块
 * @param[in] device_id 设备ID
 * @param[in] config 配置参数
 * @return WearLevelingStatus_t 初始化结果
 */
WearLevelingStatus_t WearLeveling_Init(uint8_t device_id, const WearLevelingConfig_t* config);

/**
 * @brief 反初始化磨损均衡模块
 * @param[in] device_id 设备ID
 * @return WearLevelingStatus_t 反初始化结果
 */
WearLevelingStatus_t WearLeveling_Deinit(uint8_t device_id);

/**
 * @brief 选择最适合写入的块（基于磨损均衡算法）
 * @param[in] device_id 设备ID
 * @param[in] required_size 需要的空间大小
 * @param[out] selected_block 输出参数，选中的块索引
 * @return WearLevelingStatus_t 选择结果
 */
WearLevelingStatus_t WearLeveling_SelectBlock(uint8_t device_id, uint32_t required_size, uint32_t* selected_block);

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
/**
 * @brief 更新块的擦除计数
 * @param[in] device_id 设备ID
 * @param[in] block_index 块索引
 * @return WearLevelingStatus_t 更新结果
 */
WearLevelingStatus_t WearLeveling_UpdateEraseCount(uint8_t device_id, uint32_t block_index);

/**
 * @brief 获取块的擦除计数
 * @param[in] device_id 设备ID
 * @param[in] block_index 块索引
 * @param[out] erase_count 输出参数，擦除计数
 * @return WearLevelingStatus_t 获取结果
 */
WearLevelingStatus_t WearLeveling_GetEraseCount(uint8_t device_id, uint32_t block_index, uint32_t* erase_count);

/**
 * @brief 标记块为坏块
 * @param[in] device_id 设备ID
 * @param[in] block_index 块索引
 * @return WearLevelingStatus_t 标记结果
 */
WearLevelingStatus_t WearLeveling_MarkBadBlock(uint8_t device_id, uint32_t block_index);

/**
 * @brief 检查块是否为坏块
 * @param[in] device_id 设备ID
 * @param[in] block_index 块索引
 * @param[out] is_bad 输出参数，是否为坏块
 * @return WearLevelingStatus_t 检查结果
 */
WearLevelingStatus_t WearLeveling_IsBadBlock(uint8_t device_id, uint32_t block_index, bool* is_bad);

/**
 * @brief 获取磨损均衡统计信息
 * @param[in] device_id 设备ID
 * @param[out] total_blocks 输出参数，总块数
 * @param[out] bad_blocks 输出参数，坏块数
 * @param[out] avg_erase_count 输出参数，平均擦除计数
 * @param[out] max_erase_count 输出参数，最大擦除计数
 * @return WearLevelingStatus_t 获取结果
 */
WearLevelingStatus_t WearLeveling_GetStats(uint8_t device_id, uint32_t* total_blocks, uint32_t* bad_blocks,
                                           uint32_t* avg_erase_count, uint32_t* max_erase_count);

/**
 * @brief 保存磨损均衡状态到Flash
 * @param[in] device_id 设备ID
 * @param[in] storage_addr 存储地址
 * @return WearLevelingStatus_t 保存结果
 */
WearLevelingStatus_t WearLeveling_SaveState(uint8_t device_id, uint32_t storage_addr);

/**
 * @brief 从Flash加载磨损均衡状态
 * @param[in] device_id 设备ID
 * @param[in] storage_addr 存储地址
 * @return WearLevelingStatus_t 加载结果
 */
WearLevelingStatus_t WearLeveling_LoadState(uint8_t device_id, uint32_t storage_addr);
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 使用示例：
 *
 * // 在flash_config.h中配置磨损均衡级别：
 * // #define WEAR_LEVELING_LEVEL WEAR_LEVELING_LEVEL_LIGHT  // 轻量化模式
 * // #define WEAR_LEVELING_LEVEL WEAR_LEVELING_LEVEL_FULL   // 全面管理模式
 *
 * // 初始化磨损均衡
 * WearLevelingConfig_t config = {
 *     .block_size = 4096,
 *     .total_blocks = 256,
 *     .start_address = 0x08000000
 * };
 * WearLeveling_Init(0, &config);
 *
 * // 选择块进行写入（所有级别都支持）
 * uint32_t selected_block;
 * WearLeveling_SelectBlock(0, 1024, &selected_block);
 *
 * // 轻量化模式：只提供基本的块分配
 * // 全面管理模式：提供完整的磨损均衡功能
 * #if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
 * // 更新擦除计数
 * WearLeveling_UpdateEraseCount(0, selected_block);
 *
 * // 保存状态到flash
 * WearLeveling_SaveState(0, 0x08080000);
 *
 * // 从flash加载状态
 * WearLeveling_LoadState(0, 0x08080000);
 *
 * // 获取统计信息
 * uint32_t total, bad, avg, max;
 * WearLeveling_GetStats(0, &total, &bad, &avg, &max);
 * #endif
 */

#endif /* ENABLE_WEAR_LEVELING */

#endif /* FLASH_WEAR_LEVELING_H */