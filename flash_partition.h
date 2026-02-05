#pragma once
/**
 * @file flash_partition.h
 * @brief Flash分区表管理头文件
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2025-12-29
 *
 * @details 此头文件定义了动态分区表加载机制，支持从Flash固定地址读取分区配置。
 *          分区表包含魔术数验证、CRC校验和版本控制，确保数据完整性。
 *
 * 修改历史:
 * - 2025-12-29 王洲洋 初版创建
 */

#ifndef FLASH_PARTITION_H
#define FLASH_PARTITION_H

#include <stdint.h>
#include <stdbool.h>
#include "flash_config.h"

/* ============================================================================
 * 宏定义
 * ============================================================================ */

/**
 * @brief 分区属性类型定义
 */
typedef uint32_t PartitionAttr;

/**
 * @brief 分区类型定义
 */
typedef uint32_t PartitionType;

/**
 * @brief 分区属性标志位
 */
#define PARTITION_ATTR_READ      (0x00000001U)  /**< 分区可读 */
#define PARTITION_ATTR_WRITE     (0x00000002U)  /**< 分区可写 */
#define PARTITION_ATTR_EXEC      (0x00000004U)  /**< 分区可执行 */
#define PARTITION_ATTR_SECURE    (0x00000008U)  /**< 安全分区，需要认证 */
#define PARTITION_ATTR_BACKUP    (0x00000010U)  /**< 备份分区 */
#define PARTITION_ATTR_OTA       (0x00000020U)  /**< OTA升级分区 */

/**
 * @brief 分区类型值定义
 */
#define PARTITION_TYPE_BOOTLOADER   ((PartitionType)0U)  /**< 引导加载器分区 */
#define PARTITION_TYPE_APPLICATION  ((PartitionType)1U)  /**< 应用程序分区 */
#define PARTITION_TYPE_PARAMETERS   ((PartitionType)2U)  /**< 参数分区 */
#define PARTITION_TYPE_FILESYSTEM   ((PartitionType)3U)  /**< 文件系统分区 */
#define PARTITION_TYPE_DATA         ((PartitionType)4U)  /**< 数据分区 */
#define PARTITION_TYPE_OTA          ((PartitionType)5U)  /**< OTA分区 */
#define PARTITION_TYPE_CUSTOM       ((PartitionType)6U)  /**< 自定义分区 */

/**
 * @brief 分区表相关常量
 */
#define PARTITION_TABLE_MAGIC       0x55AA5A5A  /**< 分区表魔术数 */
#define PARTITION_TABLE_VERSION     0x01000000  /**< 分区表版本号 */
#define PARTITION_NAME_MAX_LEN      16          /**< 分区名称最大长度 */

/* ============================================================================
 * 数据类型定义
 * ============================================================================ */

/**
 * @brief 校验配置类型枚举
 */
typedef enum {
    CHECKSUM_TYPE_NONE = 0,      /**< 无校验 */
    CHECKSUM_TYPE_CRC16,         /**< CRC16校验 */
    CHECKSUM_TYPE_CRC32,         /**< CRC32校验 */
    CHECKSUM_TYPE_MAX
} ChecksumType_t;

/**
 * @brief 分区表状态枚举
 */
typedef enum {
    /* === 成功状态 === */
    PARTITION_SUCCESS = 0,               /**< 操作成功 */

    /* === 参数和验证错误 === */
    PARTITION_ERROR_INVALID_PARAM,       /**< 参数错误/无效参数 */
    PARTITION_ERROR_INVALID_SIZE,        /**< 数据大小无效，不是PartitionTable_t的整数倍 */

    PARTITION_ERROR_MAGIC,               /**< 魔数验证失败 */
    PARTITION_ERROR_CRC,                 /**< CRC校验失败 */

    /* === 系统和硬件错误 === */
    PARTITION_ERROR_VERSION,             /**< 版本不兼容/版本验证失败 */
    PARTITION_ERROR_READ,                /**< 读取失败 */
    PARTITION_ERROR_COPY_FAILED,         /**< 拷贝失败 */

    /* === 资源和状态错误 === */
    PARTITION_ERROR_NOT_FOUND,           /**< 分区未找到 */
    PARTITION_ERROR_TABLE_FULL,          /**< 分区表已满 */
    PARTITION_ERROR_NOT_INITIALIZED      /**< 分区管理器未初始化 */
} PartitionStatus_t;

/* ============================================================================
 * 存储介质类型枚举（全局可用）
 * ============================================================================ */
typedef enum {
	STORAGE_TYPE_FLASH = 0,    /**< FLASH存储：写入前需要擦除 */
	STORAGE_TYPE_EEPROM,       /**< EEPROM存储：可直接写入 */
	STORAGE_TYPE_FRAM,         /**< FRAM存储：可直接写入，无限擦写次数 */
	STORAGE_TYPE_MAX
} StorageType_t;
/* ============================================================================
 * 数据结构定义
 * ============================================================================ */

/**
 * @brief 单个分区描述结构
 */
typedef struct {
    char name[PARTITION_NAME_MAX_LEN];   /**< 分区名称 */
    PartitionType type;                  /**< 分区类型 */
    uint32_t start_addr;                 /**< 起始地址 */
    uint32_t size;                       /**< 分区大小（字节） */
    PartitionAttr attributes;            /**< 分区属性（位掩码） */
    uint32_t max_erase_count;          /**< 分区最大擦除次数（0表示不限制） */
    ChecksumType_t data_checksum_type;   /**< 分区内数据的校验类型 */
    uint32_t data_checksum_range;        /**< 分区内数据的校验范围 */
    uint16_t crc;                        /**< 分区表头的CRC16 CCITT校验值 */
} PartitionEntry_t;

/**
 * @brief 分区表头结构（整体校验PartitionTable_t）
 */
typedef struct {
    uint32_t magic;                      /**< 魔术数：PARTITION_TABLE_MAGIC */
    uint32_t version;                    /**< 版本号 */
    uint32_t entry_count;                /**< 有效分区表项数量 */
    uint32_t start_addr;                 /**< 存储区起始地址 */
    uint32_t end_addr;                   /**< 存储区结束地址 */
    uint32_t sector_size;                /**< 单个扇区大小（字节） */
    uint32_t storage_type;               /**< 存储器类型：0-FLASH, 1-EEPROM, 2-FRAM */
    uint32_t device_id;                  /**< 设备ID，用于与硬件操作绑定（FlashEx_Operations_t.ID） */
    uint16_t crc;                        /**< 分区表头的CRC16 CCITT校验值 */
} PartitionTableHeader_t;

/**
 * @brief 分区表结构
 */
typedef struct {
    PartitionTableHeader_t header;       /**< 分区表头 */
    PartitionEntry_t entries[MAX_PARTITION_COUNT]; /**< 分区表项数组 */
} PartitionTable_t;

/* ============================================================================
 * CRC校验函数声明
 * ============================================================================ */

/**
 * @brief 计算数据的CRC16 CCITT校验值
 * @param[in] data 数据指针
 * @param[in] length 数据长度（字节数）
 * @return uint16_t CRC16 CCITT校验值
 * @note 多项式：0x1021，初始值：0xFFFF
 */
uint16_t CRC16_CCITT_Calculate(const uint8_t* data, uint32_t length);

/**
 * @brief 验证数据的CRC16 CCITT校验和
 * @param[in] data 数据指针
 * @param[in] length 数据长度
 * @param[in] expected_crc 期望的CRC值
 * @return bool true-校验成功，false-校验失败
 */
bool CRC16_CCITT_Verify(const uint8_t* data, uint32_t length, uint16_t expected_crc);

/**
 * @brief 计算数据的CRC32校验值
 * @param[in] data 数据指针
 * @param[in] length 数据长度（字节数）
 * @return uint32_t CRC32校验值
 * @note 多项式：0x04C11DB7，初始值：0xFFFFFFFF
 */
uint32_t CRC32_Calculate(const uint8_t* data, uint32_t length);

/**
 * @brief 验证数据的CRC32校验和
 * @param[in] data 数据指针
 * @param[in] length 数据长度
 * @param[in] expected_crc 期望的CRC值
 * @return bool true-校验成功，false-校验失败
 */
bool CRC32_Verify(const uint8_t* data, uint32_t length, uint32_t expected_crc);

/* ============================================================================
 * 公共API函数声明
 * ============================================================================ */

/**
 * @brief 获取分区数量
 * @param[in] ctx 分区表上下文指针
 * @return uint32_t 当前加载的分区数量
 */
uint32_t PartitionManager_GetCount(const PartitionTable_t* ctx);

/**
 * @brief 通过分区名称查找分区
 * @param[in] ctx 分区表上下文指针
 * @param[in] name 分区名称
 * @return const PartitionEntry_t* 分区信息指针，NULL表示未找到
 */
const PartitionEntry_t* PartitionManager_GetPartitionByName(const PartitionTable_t* ctx, const char* name);

/**
 * @brief 通过地址查找所在分区
 * @param[in] ctx 分区表上下文指针
 * @param[in] addr 要查找的地址
 * @return const PartitionEntry_t* 包含该地址的分区指针，NULL表示不在任何分区内
 */
const PartitionEntry_t* PartitionManager_GetPartitionByAddr(const PartitionTable_t* ctx, uint32_t addr);

/**
 * @brief 通过索引获取分区
 * @param[in] ctx 分区表上下文指针
 * @param[in] index 分区索引（0 ~ count-1）
 * @return const PartitionEntry_t* 分区信息指针，NULL表示索引无效
 */
const PartitionEntry_t* PartitionManager_GetPartitionByIndex(const PartitionTable_t* ctx, uint32_t index);

/**
 * @brief 验证分区表完整性
 * @param[in] ctx 分区表上下文指针
 * @return PartitionStatus_t 验证结果
 */
PartitionStatus_t PartitionManager_ValidateTable(const PartitionTable_t* ctx);

/**
 * @brief 根据设备ID查找已加载的分区表
 * @param[in] device_id 设备ID（与 FlashEx_Operations_t.ID 对应）
 * @return const PartitionTable_t* 找到返回指针，未找到返回 NULL
 */
const PartitionTable_t* PartitionManager_GetTableByDeviceId(uint32_t device_id);

/**
 * @brief 获取指定设备的存储器类型（从分区表头读取）
 * @param[in] device_id 设备ID
 * @return StorageType_t 存储类型，失败返回 STORAGE_TYPE_MAX
 */
StorageType_t Flash_GetStorageType(uint8_t device_id);

/**
 * @brief 获取指定设备的扇区大小（从分区表头读取）
 * @param[in] device_id 设备ID
 * @return uint32_t 扇区大小，失败返回0
 */
uint32_t Flash_GetSectorSize(uint8_t device_id);

///**
// * @brief 校验分区内存储的数据
// * @param[in] entry 分区条目指针
// * @param[in] data 分区内数据的指针
// * @param[in] data_size 数据大小
// * @param[in] expected_checksum 期望的校验和
// * @return PartitionStatus_t 校验结果
// */
//PartitionStatus_t PartitionManager_ValidatePartitionData(const PartitionEntry_t* entry,
//    const uint8_t* data, uint32_t data_size, uint32_t expected_checksum);

/**
 * @brief 安全地将数据拷贝到分区表条目（要求数据大小为PartitionTable_t的整数倍）
 * @param[in] index 目标条目索引
 * @param[in] source_data 源数据指针（任意类型）
 * @param[in] data_size 要拷贝的数据总字节数
 * @return PartitionStatus_t 操作结果状态码
 *
 * @note 此函数会强制验证数据大小是否为PartitionTable_t的整数倍，否则拒绝操作。
 *       用于从外部接口（如通信协议、文件解析）接收数据并写入分区表的场景，确保数据块完整性。
 */
PartitionStatus_t PartitionTable_CopyToEntry(uint32_t index, const void* source_data, size_t data_size);

#endif /* FLASH_PARTITION_H */ 