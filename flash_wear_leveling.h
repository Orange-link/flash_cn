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

#include "flash_config.h"

#ifdef ENABLE_WEAR_LEVELING

#include <stdint.h>
#include <stdbool.h>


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
 * @brief 块信息结构体 轻量化模式下只会记录，全面管理模式下需要再在写入WearLevelingStateHeader_t后写入内存记录
 */
typedef struct {
    uint32_t erase_count;    /**< 擦除计数 */
    uint32_t last_access;    /**< 最后访问时间戳 */
    bool is_bad;            /**< 是否为坏块 */
} WearLevelingBlockInfo_t;

/**
 * @brief 磨损均衡配置结构体 初始化信息
 */
typedef struct {
    uint8_t ID;                /**< 方案ID号 */
    uint8_t flash_device_id;   /**< 对应的Flash设备ID（与FlashEx_Operations_t.ID对应，全面管理模式必填） */
    uint32_t block_size;        /**< 块大小 */
    uint32_t total_blocks;      /**< 总块数 */
    uint32_t start_address;     /**< 起始地址 */
    uint32_t max_erase_count;   /**< 单块允许的最大擦除次数（0 表示不限制）,在轻量化管理下，该参数无意义 */
    uint32_t state_addr;        /**< 磨损状态持久化地址（0表示不自动保存；仅全面管理模式有效） */
    uint32_t* erase_counts;     /**< 指向外部擦除次数数组（轻量化模式可选） */
} WearLevelingConfig_t;

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
/**
 * @brief 磨损均衡状态存储结构体，在全面管理模式下需要写入扇区，描述了整个磨损均衡区域的情况
 */
typedef struct {
    uint32_t magic;                      /**< 魔术数 */
    uint32_t version;                    /**< 版本号 */
    uint32_t total_blocks;               /**< 总块数 */
    uint32_t bad_block_count;            /**< 坏块数量 */
    uint32_t erase_data_size;            /**< 擦除数据大小 */
} WearLevelingStateHeader_t;

#define WEAR_LEVELING_STATE_MAGIC     0x574C5354U  /**< "WLST" */
#define WEAR_LEVELING_STATE_VERSION   0x00010000U
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/* ============================================================================
 * 函数声明
 * ============================================================================ */

/**
 * @brief 初始化磨损均衡模块，面向用户的注册函数，用户可以用这个函数指定自己的磨损均衡方案
 * @param[in] config 配置参数
 * @return WearLevelingStatus_t 初始化结果
 */
WearLevelingStatus_t WearLeveling_Init(const WearLevelingConfig_t* config);

/**
 * @brief 反初始化磨损均衡模块
 * @param[in] id 用户已经安装的磨损均衡方案编号
 * @return WearLevelingStatus_t 反初始化结果
 */
WearLevelingStatus_t WearLeveling_Deinit(uint8_t id);

/**
 * @brief 计算块索引对应的地址
 * @param device_id 设备ID
 * @param block_index 块索引
 * @return uint32_t 块起始地址
 */
uint32_t WearLeveling_GetBlockAddress(uint8_t device_id, uint32_t required_size, uint32_t *block_index);

/**
 * @brief 选择最适合写入的块（基于磨损均衡算法）
 * @param[in] required_size 需要的空间大小
 * @param[out] selected_block 输出参数，选中的块索引
 * @return WearLevelingStatus_t 选择结果
 */
WearLevelingStatus_t WearLeveling_SelectBlock(uint8_t id, uint32_t required_size, uint32_t* selected_block);

/**
 * @brief 选择最适合写入的地址（基于磨损均衡算法）
 * @param[in] required_size 需要的空间大小
 * @param[out] selected_block 输出参数，选中的块索引
 * @return WearLevelingStatus_t 选择结果
 */
WearLevelingStatus_t WearLeveling_SelectAddr(uint8_t id, uint32_t required_size, uint32_t* addr);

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

/**
 * @brief 全面管理模式：自动选块、擦除并写入数据，写后更新磨损计数并自动持久化状态
 * @param[in] id       磨损均衡方案ID
 * @param[in] data     待写入数据指针
 * @param[in] size     数据大小（字节）
 * @return WearLevelingStatus_t 操作结果
 */
WearLevelingStatus_t WearLeveling_Write(uint8_t id, const void* data, uint32_t size);

/**
 * @brief 全面管理模式：从指定块读取数据
 * @param[in]  id          磨损均衡方案ID
 * @param[in]  block_index 块索引
 * @param[out] buffer      接收缓冲区
 * @param[in]  size        读取大小（字节）
 * @return WearLevelingStatus_t 操作结果
 */
WearLevelingStatus_t WearLeveling_Read(uint8_t id, uint32_t block_index, void* buffer, uint32_t size);
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 使用示例：
 *
 */

#endif /* ENABLE_WEAR_LEVELING */

#endif /* FLASH_WEAR_LEVELING_H */