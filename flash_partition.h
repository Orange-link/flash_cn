#pragma once
/**
* 文件名称: flash_partition.h
* 作者: 王洲洋
* 邮箱: Wzy503127902@163.com
* 创建日期: 2025-12-29
* 文件描述:此头文件定义了动态分区表加载机制，支持从Flash固定地址读取分区配置。
*分区表包含魔术数验证、CRC校验和版本控制，确保数据完整性。
*
* 版本号:	V1.0
* 修改历史:
* - 2025-12-29 王洲洋 初版
*/


#ifndef FLASH_PARTITION_H
#define FLASH_PARTITION_H

#include <stdint.h>
#include <stdbool.h>
#include "flash_config.h"

/*********************************************************************
* 宏定义
**********************************************************************/
typedef uint32_t PartitionAttr;
typedef uint32_t PartitionType;

/**
* @brief 分区属性标志位  PartitionAttr
*/
#define PARTITION_ATTR_READ      (0x00000001U)  ///< 分区可读
#define PARTITION_ATTR_WRITE     (0x00000002U)  ///< 分区可写
#define PARTITION_ATTR_EXEC      (0x00000004U)  ///< 分区可执行

    /* 功能与安全属性 */
#define PARTITION_ATTR_SECURE    (0x00000008U)  ///< 安全分区，需要认证
#define PARTITION_ATTR_BACKUP    (0x00000010U)  ///< 备份分区
#define PARTITION_ATTR_OTA       (0x00000020U)  ///< OTA升级分区

  /* 分区类型值定义 PartitionType*/
#define PARTITION_TYPE_BOOTLOADER   ((PartitionType)0U)
#define PARTITION_TYPE_APPLICATION  ((PartitionType)1U)
#define PARTITION_TYPE_PARAMETERS   ((PartitionType)2U)
#define PARTITION_TYPE_FILESYSTEM   ((PartitionType)3U)
#define PARTITION_TYPE_DATA         ((PartitionType)4U)
#define PARTITION_TYPE_OTA          ((PartitionType)5U)
#define PARTITION_TYPE_CUSTOM        ((PartitionType)6U)

/*********************************************************************
* 函数状态码
**********************************************************************/

typedef enum {
    PARTITION_SUCCESS = 0,               /* 操作成功 */
    PARTITION_ERROR_INVALID_PARAM,       /* 参数错误 */
    PARTITION_ERROR_MAGIC,               /* 魔数验证失败 */
    PARTITION_ERROR_CRC,                 /* CRC校验失败 */
    PARTITION_ERROR_VERSION,             /* 版本不兼容 */
    PARTITION_ERROR_READ,                /* 读取失败 */
    PARTITION_ERROR_NOT_FOUND,           /* 分区未找到 */
    PARTITION_ERROR_TABLE_FULL,          /* 分区表已满 */
    PARTITION_ERROR_NOT_INITIALIZED,    /* 分区管理器未初始化 */
    PARTITION_ERROR_INVALID_SIZE        /* 新增：数据大小无效，不是PartitionTable_t的整数倍 */
} PartitionStatus_t;
/*********************************************************************
* 数据结构定义
**********************************************************************/
/**
* @brief 单个存储器描述结构
*/
typedef struct {
    char name[PARTITION_NAME_MAX_LEN];  /* 分区名称 */
    PartitionType type;                /* 分区类型 */
    uint32_t start_addr;                 /* 起始地址 */
    uint32_t size;                       /* 分区大小（字节） */
    PartitionAttr attributes;                 /* 分区属性（位掩码） */
} PartitionEntry_t;

/**
* @brief 分区表头结构（使用CRC16 CCITT）//考虑兼容性64位对齐
*/
typedef struct {
    uint32_t magic;                      /* 魔术数：PARTITION_TABLE_MAGIC */
    uint32_t version;                    /* 版本号 */
    uint32_t entry_count;                /* 有效分区表项数量 */
    uint16_t crc;                      /* 整个分区表的CRC16 CCITT校验值 */
    uint32_t start_addr;               /* 存储区起始地址 */
    uint32_t end_addr;               /* 存储区结束地址 */
    
} PartitionTableHeader_t;

/**
* @brief 分区表结构
*/
typedef struct {
    PartitionTableHeader_t header;       /* 分区表头 */
    PartitionEntry_t entries[MAX_PARTITION_COUNT]; /* 分区表项数组 */
} PartitionTable_t;


/*********************************************************************
* CRC16 CCITT 函数声明
**********************************************************************/

/**
* @brief 计算数据的CRC16 CCITT校验值
* @param data 数据指针
* @param length 数据长度（字节数）
* @return uint16_t CRC16 CCITT校验值
* @note 多项式：0x1021，初始值：0xFFFF
*/
uint16_t CRC16_CCITT_Calculate(const uint8_t* data, uint32_t length);

/**
* @brief 验证数据的CRC16 CCITT校验和
* @param data 数据指针
* @param length 数据长度
* @param expected_crc 期望的CRC值
* @return bool true-校验成功，false-校验失败
*/
bool CRC16_CCITT_Verify(const uint8_t* data, uint32_t length, uint16_t expected_crc);

/*********************************************************************
* 公共API函数声明
**********************************************************************/

/**
* @brief 获取分区数量
* @return uint32_t 当前加载的分区数量
*/
uint32_t PartitionManager_GetCount(const PartitionTable_t* ctx);

/**
* @brief 通过分区名称查找分区
* @param name 分区名称
* @return const PartitionEntry_t* 分区信息指针，NULL表示未找到
*/
const PartitionEntry_t* PartitionManager_GetPartitionByName(const PartitionTable_t* ctx, const char* name);
/**
* @brief 通过地址查找所在分区
* @param addr 要查找的地址
* @return const PartitionEntry_t* 包含该地址的分区指针，NULL表示不在任何分区内
*/
const PartitionEntry_t* PartitionManager_GetPartitionByAddr(const PartitionTable_t* ctx, uint32_t addr);

/**
* @brief 通过索引获取分区
* @param index 分区索引（0 ~ count-1）
* @return const PartitionEntry_t* 分区信息指针，NULL表示索引无效
*/
const PartitionEntry_t* PartitionManager_GetPartitionByIndex(const PartitionTable_t* ctx, uint32_t index);

/**
* @brief 验证分区表完整性
* @return PartitionStatus_t 验证结果
*/
PartitionStatus_t PartitionManager_ValidateTable(const PartitionTable_t* ctx);

/**
 * @brief 安全地将数据拷贝到分区表条目（要求数据大小为PartitionTable_t的整数倍）
 * @param index 目标条目索引
 * @param source_data 源数据指针（任意类型）
 * @param data_size 要拷贝的数据总字节数
 * @return PartitionStatus_t 操作结果状态码
 *
 * @note 此函数会强制验证数据大小是否为PartitionTable_t的整数倍，否则拒绝操作。
 *       用于从外部接口（如通信协议、文件解析）接收数据并写入分区表的场景，确保数据块完整性。
 */
PartitionStatus_t PartitionTable_CopyToEntry(uint32_t index,const void* source_data,size_t data_size);


#endif 