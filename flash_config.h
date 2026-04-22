#pragma once
/**
 * @file flash_config.h
 * @brief Flash库配置头文件
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2025-12-29
 *
 * @details Flash库区块裁剪配置，通过宏定义管控选择需要的功能。
 *
 * 修改历史:
 * - 2025-12-29 王洲洋 初版创建
 */

#ifndef FLASH_CONFIG_H
#define FLASH_CONFIG_H

#include <stdint.h>
#include <stdbool.h>

/*********************************************************************
* .a库编译配置相关
**********************************************************************/
//c库版本 改值决定其所依赖的标准库 0-C99 1-C++
#define C_VERSION 0	

/*********************************************************************
 * 存储芯片通用配置
 **********************************************************************/
 /* 存储器数量 */
#define PARAMETER_NVRAM_COUNT           3

/* 最大分区数量 */
#define MAX_PARTITION_COUNT           16

/* 分区命名最大长度 */
#define PARTITION_NAME_MAX_LEN        16

/* 分区表魔术数，用于识别有效分区表 */
#define PARTITION_TABLE_MAGIC         0x55AA5A5A

/* 分区表版本 (PARTITION_TABLE_VERSION>>24)为主要版本，主要版本相同即认为兼容*/
#define PARTITION_TABLE_VERSION       0x00010000


/*********************************************************************
* 区块裁剪功能模块配置
**********************************************************************/
/* CRC校验等级，该值决定了对数据存储安全性能的校验程度
* 用户需要根据自己的实际情况在效率与安全性上进行权衡
*  CRC_LEVEL1  对存储结构头进行校验
*  CRC_LEVEL2  对每个分区进行各自的校验
*/
#define CRC_LEVEL1	(0x01U)    
//#define CRC_LEVEL2	(0x02U)  

/* 启用磨损均衡功能
* 磨损均衡可以延长flash寿命，通过均匀分布擦写操作
* 启用后会增加内存使用和计算开销
*/
#define ENABLE_WEAR_LEVELING

/* 磨损均衡级别配置
* WEAR_LEVELING_LEVEL_LIGHT: 轻量化模式，只提供简单的轮询分配
* WEAR_LEVELING_LEVEL_FULL:  全面管理模式，跟踪擦除计数和坏块
*/
#ifdef ENABLE_WEAR_LEVELING
#define WEAR_LEVELING_LEVEL_LIGHT    (1U)  // 轻量化模式
#define WEAR_LEVELING_LEVEL_FULL     (2U)  // 全面管理模式

#define WEAR_LEVELING_COUNT    5  // 可以配置的磨损均衡方案最大数量

// 默认使用轻量化管理模式
#ifndef WEAR_LEVELING_LEVEL
#define WEAR_LEVELING_LEVEL          WEAR_LEVELING_LEVEL_LIGHT
#endif
#endif

/* 启动模式定义 多开会也只会执行一个，BOOT_MODE_ARG优先级最高，按顺序依次降低*/
/* 由用户传入合法结构体启动*/
#define BOOT_MODE_ARG              (0x01U)
/* 由指定内存读取内存头启动*/
//#define BOOT_MODE_MEMEORY            (0x02U)
/* 由指定内存读取内存头启动的相关配置*/
#ifdef BOOT_MODE_MEMEORY
/* 读取固定存储区使用的注册函数组ID */
#define PARTITION_TABLE_BASE_OPID  0
/* 分区表在Flash中的固定存储地址 */
#define PARTITION_TABLE_BASE_ADDRESS  0x0800F000 
#endif


/* ============================================================================
 * 性能优化配置
 * ============================================================================ */

/*********************************************************************
 * 键值存储（KVStore）模块配置
 **********************************************************************/
/* 启用键值存储功能
 * 键值存储基于哈希表对存储块内的数据进行 key-value 管理
 * 启用后会增加 RAM 使用（哈希表索引）和少量计算开销
 */
#define ENABLE_KVSTORE

/* 键值存储管理模式
 * KVSTORE_MODE_MANUAL: 手动模式，只根据哈希表计算 key 对应的存储偏移地址，
 *                      由用户自行调用读写函数
 * KVSTORE_MODE_AUTO:   自动模式，库内部使用已注册的 FlashEx 读写函数完成
 *                      存储块内的数据读写，用户只需传入 key 和数据
 */
#ifdef ENABLE_KVSTORE
#define KVSTORE_MODE_MANUAL    (1U)   /* 手动模式 */
#define KVSTORE_MODE_AUTO      (2U)   /* 自动模式 */

/* 默认使用手动模式 */
#ifndef KVSTORE_MODE
#define KVSTORE_MODE           KVSTORE_MODE_MANUAL
#endif
#endif /* ENABLE_KVSTORE */

#endif /* FLASH_CONFIG_H */