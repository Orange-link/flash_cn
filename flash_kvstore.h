#pragma once
/**
 * @file flash_kvstore.h
 * @brief Flash 键值存储模块头文件
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2026-04-22
 *
 * @details 基于哈希表的键值存储模块，对指定存储块进行 key-value 管理。
 *          支持手动模式（仅返回地址偏移）和自动模式（内部调用 FlashEx 读写）。
 *
 * 修改历史:
 * - 2026-04-22 王洲洋 初版创建
 */

#ifndef FLASH_KVSTORE_H
#define FLASH_KVSTORE_H

#include "flash_config.h"

#ifdef ENABLE_KVSTORE

#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * 模块参数默认配置（可在包含本文件前通过宏定义覆盖）
 * ============================================================================ */

/* 可同时管理的 KVStore 实例最大数量 */
#ifndef KVSTORE_MAX_COUNT
#define KVSTORE_MAX_COUNT      4
#endif

/* key 字符串最大长度（含终止符） */
#ifndef KVSTORE_KEY_MAX_LEN
#define KVSTORE_KEY_MAX_LEN    16
#endif

/* 单个 KVStore 实例中哈希桶数量，应为质数以减少碰撞 */
#ifndef KVSTORE_BUCKET_COUNT
#define KVSTORE_BUCKET_COUNT   17
#endif

/* 单个 value 最大字节数 */
#ifndef KVSTORE_VALUE_MAX_SIZE
#define KVSTORE_VALUE_MAX_SIZE 256
#endif

/* 若未指定模式，默认使用手动模式（即使未定义 KVSTORE_MODE 也保证安全降级） */
#ifndef KVSTORE_MODE
#define KVSTORE_MODE           KVSTORE_MODE_MANUAL
#endif

/* ============================================================================
 * 数据类型定义
 * ============================================================================ */

/**
 * @brief KVStore 操作状态码枚举
 */
typedef enum {
    KVSTORE_SUCCESS = 0,               /**< 操作成功 */
    KVSTORE_ERROR_INVALID_PARAM,       /**< 参数错误 */
    KVSTORE_ERROR_NOT_INITIALIZED,     /**< 实例未初始化 */
    KVSTORE_ERROR_KEY_NOT_FOUND,       /**< 键不存在 */
    KVSTORE_ERROR_KEY_EXISTS,          /**< 键已存在（仅 Set 新建时） */
    KVSTORE_ERROR_NO_SPACE,            /**< 存储块空间不足 */
    KVSTORE_ERROR_VALUE_TOO_LARGE,     /**< value 超过最大限制 */
    KVSTORE_ERROR_READ_FAILED,         /**< 底层读取失败（自动模式） */
    KVSTORE_ERROR_WRITE_FAILED,        /**< 底层写入失败（自动模式） */
    KVSTORE_ERROR_FULL,                /**< 哈希表已满，无法再新增键 */
    KVSTORE_ERROR_TABLE_FULL           /**< 实例表已满 */
} KVStoreStatus_t;

/**
 * @brief 单个键值条目在存储块内的描述
 *
 * @note  在 Flash 中按此布局紧密存储，magic 用于识别有效条目
 */
typedef struct {
    uint32_t magic;                        /**< 魔术数：KVSTORE_ENTRY_MAGIC */
    char     key[KVSTORE_KEY_MAX_LEN];     /**< 键字符串 */
    uint32_t value_size;                   /**< value 实际字节数 */
    uint32_t block_offset;                 /**< value 在存储块内的起始偏移（字节） */
    uint16_t crc;                          /**< 条目头的 CRC16 CCITT 校验值（不含 crc 本身） */
} KVStoreEntry_t;

/**
 * @brief 哈希桶节点（RAM 索引，不写入 Flash）
 */
typedef struct KVStoreBucketNode {
    char     key[KVSTORE_KEY_MAX_LEN];     /**< 键字符串（冗余存储，避免每次查找时读 Flash） */
    uint32_t block_offset;                 /**< value 在存储块内的起始偏移 */
    uint32_t value_size;                   /**< value 字节数 */
    struct KVStoreBucketNode* next;        /**< 链地址法处理碰撞 */
} KVStoreBucketNode_t;

/**
 * @brief KVStore 实例配置结构体（用户初始化时传入）
 */
typedef struct {
    uint8_t  ID;                /**< 实例 ID，范围 0 ~ KVSTORE_MAX_COUNT-1 */
    uint8_t  device_id;         /**< 绑定的 Flash 设备 ID（与 FlashEx_Operations_t.ID 对应） */
    uint32_t block_start_addr;  /**< 此 KVStore 管理的存储块起始地址 */
    uint32_t block_size;        /**< 存储块总大小（字节） */
} KVStoreConfig_t;

/**
 * @brief KVStore 实例运行时状态（内部维护，对用户不透明）
 */
typedef struct {
    bool             is_initialized;                          /**< 是否已初始化 */
    KVStoreConfig_t  config;                                  /**< 实例配置副本 */
    KVStoreBucketNode_t* buckets[KVSTORE_BUCKET_COUNT];       /**< 哈希桶数组 */
    uint32_t         used_offset;                             /**< 当前已使用的偏移量（追加写入游标） */
    uint32_t         entry_count;                             /**< 已存储的键值对数量 */
} KVStoreInstance_t;

/* ============================================================================
 * 宏定义
 * ============================================================================ */

/** 存储块头魔术数，用于识别已格式化的 KVStore 存储块 */
#define KVSTORE_BLOCK_MAGIC    0x4B565354U   /**< "KVST" */

/** 单个条目头魔术数 */
#define KVSTORE_ENTRY_MAGIC    0x4B564554U   /**< "KVET" */

/* ============================================================================
 * 函数声明
 * ============================================================================ */

/**
 * @brief 初始化一个 KVStore 实例
 *
 * @details 初始化后会扫描存储块，将已有条目加载到 RAM 哈希索引中。
 *          自动模式下需先注册对应 device_id 的 FlashEx 操作集。
 *
 * @param[in] config 实例配置指针
 * @return KVStoreStatus_t 操作结果
 */
KVStoreStatus_t KVStore_Init(const KVStoreConfig_t* config);

/**
 * @brief 反初始化一个 KVStore 实例，释放 RAM 哈希索引
 *
 * @param[in] id 实例 ID
 * @return KVStoreStatus_t 操作结果
 */
KVStoreStatus_t KVStore_Deinit(uint8_t id);

/**
 * @brief 格式化存储块，清除所有键值数据
 *
 * @details 仅自动模式下执行实际擦除；手动模式下仅重置 RAM 索引。
 *
 * @param[in] id 实例 ID
 * @return KVStoreStatus_t 操作结果
 */
KVStoreStatus_t KVStore_Format(uint8_t id);

/**
 * @brief 查询指定 key 是否存在
 *
 * @param[in] id  实例 ID
 * @param[in] key 键字符串
 * @return true-存在，false-不存在或参数错误
 */
bool KVStore_Exists(uint8_t id, const char* key);

/* ============================================================================
 * 手动模式 / 自动模式公共查询接口
 * ============================================================================ */

/**
 * @brief 根据 key 查询对应 value 在存储块内的绝对地址和大小
 *
 * @details 手动模式和自动模式均可调用。
 *          返回的地址为：block_start_addr + block_offset。
 *
 * @param[in]  id           实例 ID
 * @param[in]  key          键字符串
 * @param[out] out_addr     输出：value 的绝对存储地址
 * @param[out] out_size     输出：value 的字节数
 * @return KVStoreStatus_t 操作结果
 */
KVStoreStatus_t KVStore_GetAddr(uint8_t id, const char* key,
                                uint32_t* out_addr, uint32_t* out_size);

#if KVSTORE_MODE >= KVSTORE_MODE_AUTO
/* ============================================================================
 * 自动模式接口（KVSTORE_MODE >= KVSTORE_MODE_AUTO）
 * ============================================================================ */

/**
 * @brief 写入或更新一个键值对
 *
 * @details 若 key 已存在且新 value 大小相同，原地覆写；
 *          否则追加写入并更新 RAM 索引（旧空间标记为无效，等待碎片整理）。
 *
 * @param[in] id         实例 ID
 * @param[in] key        键字符串
 * @param[in] value      value 数据指针
 * @param[in] value_size value 字节数
 * @return KVStoreStatus_t 操作结果
 */
KVStoreStatus_t KVStore_Set(uint8_t id, const char* key,
                            const void* value, uint32_t value_size);

/**
 * @brief 读取指定 key 的 value
 *
 * @param[in]  id           实例 ID
 * @param[in]  key          键字符串
 * @param[out] buffer       接收缓冲区
 * @param[in]  buffer_size  缓冲区大小（字节）
 * @param[out] out_size     实际读取的字节数（可为 NULL）
 * @return KVStoreStatus_t 操作结果
 */
KVStoreStatus_t KVStore_Get(uint8_t id, const char* key,
                            void* buffer, uint32_t buffer_size,
                            uint32_t* out_size);

/**
 * @brief 删除指定 key
 *
 * @details 将 Flash 中条目头魔术数置为无效值，并从 RAM 索引中移除。
 *          实际空间在下次 GC 整理时回收。
 *
 * @param[in] id  实例 ID
 * @param[in] key 键字符串
 * @return KVStoreStatus_t 操作结果
 */
KVStoreStatus_t KVStore_Delete(uint8_t id, const char* key);

/**
 * @brief 碎片整理（GC）
 *
 * @details 将所有有效键值数据紧凑重写到存储块头部，回收被删除或覆写遗留的碎片空间。
 *          操作耗时较长，建议在空闲时或空间不足时调用。
 *
 * @param[in] id 实例 ID
 * @return KVStoreStatus_t 操作结果
 */
KVStoreStatus_t KVStore_GC(uint8_t id);

#endif /* KVSTORE_MODE >= KVSTORE_MODE_AUTO */

#endif /* ENABLE_KVSTORE */

#endif /* FLASH_KVSTORE_H */
