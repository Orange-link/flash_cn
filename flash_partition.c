/**
 * @file flash_partition.c
 * @brief Flash分区表管理实现
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2025-12-29
 *
 * @details 此文件实现了从Flash固定地址动态加载分区表的功能，
 *          包含CRC校验、版本验证和分区查找等核心功能。
 *
 * 修改历史:
 * - 2025-12-29 王洲洋 初版创建
 */

#include "flash_partition.h"
#include <string.h>
#include <stddef.h>

/* ============================================================================
 * 全局变量定义
 * ============================================================================ */

/**
 * @brief 全局分区表数组
 */
static PartitionTable_t g_partition_table[PARAMETER_NVRAM_COUNT];

/* ============================================================================
 * 内部函数声明
 * ============================================================================ */

/**
 * @brief 验证分区表内容
 * @param[in] table 分区表指针
 * @return PartitionStatus_t 验证结果
 */
static PartitionStatus_t validate_partition_table_content(const PartitionTable_t* table);

/* ============================================================================
 * CRC16 CCITT 算法实现
 * ============================================================================ */

/**
 * @brief CRC16 CCITT 校验值计算
 * @param[in] data 指向需要计算CRC的数据缓冲区的指针
 * @param[in] length 数据的长度（字节数）
 * @return uint16_t 计算得到的16位CRC校验值
 * @note 多项式：0x1021，初始值：0xFFFF
 */
uint16_t CRC16_CCITT_Calculate(const uint8_t* data, uint32_t length) {
    if (data == NULL || length == 0) {
        return 0xFFFF;
    }

    uint16_t crc = 0xFFFF;  // 初始化CRC寄存器
    uint32_t i;
    uint8_t j;

    // 遍历每一个字节
    for (i = 0; i < length; i++) {
        // 将当前数据字节与CRC寄存器的高位字节进行异或
        crc ^= ((uint16_t)data[i] << 8);

        // 处理当前字节的8个位
        for (j = 0; j < 8; j++) {
            // 检查当前CRC寄存器的最高位（第15位）是否为1
            if (crc & 0x8000) {
                // 如果为1，则执行“移位和异或”操作
                crc = (crc << 1) ^ 0x1021; // 与多项式异或
            }
            else {
                // 如果为0，则仅执行移位操作
                crc = crc << 1;
            }
            // 确保结果始终为16位（在某些编译器上左移可能不会自动截断高位）
            crc &= 0xFFFF;
        }
    }
    return crc;
}

/**
 * @brief 验证数据的CRC16 CCITT校验和
 * @param[in] data 数据指针
 * @param[in] length 数据长度
 * @param[in] expected_crc 期望的CRC值
 * @return bool true-校验成功，false-校验失败
 */
bool CRC16_CCITT_Verify(const uint8_t* data, uint32_t length, uint16_t expected_crc) {
    uint16_t calculated_crc = CRC16_CCITT_Calculate(data, length);
    return (calculated_crc == expected_crc);
}

/**
 * @brief 计算数据的CRC32校验值
 * @param[in] data 数据指针
 * @param[in] length 数据长度（字节数）
 * @return uint32_t CRC32校验值
 * @note 多项式：0x04C11DB7，初始值：0xFFFFFFFF
 */
uint32_t CRC32_Calculate(const uint8_t* data, uint32_t length) {
    if (data == NULL || length == 0) {
        return 0xFFFFFFFF;
    }

    uint32_t crc = 0xFFFFFFFF;  // 初始化CRC寄存器
    uint32_t i;
    uint8_t j;

    // 遍历每一个字节
    for (i = 0; i < length; i++) {
        crc ^= ((uint32_t)data[i] << 24);  // 将数据字节移到最高位

        // 处理当前字节的8个位
        for (j = 0; j < 8; j++) {
            if (crc & 0x80000000) {  // 检查最高位
                crc = (crc << 1) ^ 0x04C11DB7;  // 左移并异或多项式
            } else {
                crc = crc << 1;  // 仅左移
            }
            crc &= 0xFFFFFFFF;  // 确保32位
        }
    }

    return crc;
}

/**
 * @brief 验证数据的CRC32校验和
 * @param[in] data 数据指针
 * @param[in] length 数据长度
 * @param[in] expected_crc 期望的CRC值
 * @return bool true-校验成功，false-校验失败
 */
bool CRC32_Verify(const uint8_t* data, uint32_t length, uint32_t expected_crc) {
    uint32_t calculated_crc = CRC32_Calculate(data, length);
    return (calculated_crc == expected_crc);
}

/* ============================================================================
 * 内部辅助函数实现
 * ============================================================================ */

/**
 * @brief 验证分区表内容的合理性
 * @param[in] table 要验证的分区表
 * @return PartitionStatus_t 验证结果
 */
static PartitionStatus_t validate_partition_table_content(const PartitionTable_t* table) {
    if (table == NULL) {
        return PARTITION_ERROR_INVALID_PARAM;
    }

    /* 检查分区重叠和地址有效性 */
    for (uint32_t i = 0; i < table->header.entry_count; i++) {
        const PartitionEntry_t* entry1 = &table->entries[i];

        if (entry1->size == 0 || entry1->name[0] == '\0') {
            return PARTITION_ERROR_INVALID_PARAM;
        }

        for (uint32_t j = i + 1; j < table->header.entry_count; j++) {
            const PartitionEntry_t* entry2 = &table->entries[j];
            uint32_t entry1_end = entry1->start_addr + entry1->size;
            uint32_t entry2_end = entry2->start_addr + entry2->size;

            if (!(entry1_end <= entry2->start_addr || entry2_end <= entry1->start_addr)) {
                return PARTITION_ERROR_INVALID_PARAM;
            }
        }
    }
    return PARTITION_SUCCESS;
}



/* ============================================================================
 * 公共API函数实现
 * ============================================================================ */

/**
 * @brief 获取分区数量
 * @param[in] ctx 分区表上下文指针
 * @return uint32_t 当前加载的分区数量
 */
uint32_t PartitionManager_GetCount(const PartitionTable_t* ctx) {
    if (ctx == NULL) {
        return 0;
    }
    return ctx->header.entry_count;
}

/**
 * @brief 通过分区名称查找分区
 * @param[in] ctx 分区表上下文指针
 * @param[in] name 分区名称
 * @return const PartitionEntry_t* 分区信息指针，NULL表示未找到
 */
const PartitionEntry_t* PartitionManager_GetPartitionByName(const PartitionTable_t* ctx, const char* name) {
    if (ctx == NULL || name == NULL) {
        return NULL;
    }

    for (uint32_t i = 0; i < ctx->header.entry_count; i++) {
        if (strcmp(ctx->entries[i].name, name) == 0) {
            return &ctx->entries[i];
        }
    }
    return NULL;
}
/**
 * @brief 通过地址查找所在分区
 * @param[in] ctx 分区表上下文指针
 * @param[in] addr 要查找的地址
 * @return const PartitionEntry_t* 包含该地址的分区指针，NULL表示不在任何分区内
 */
const PartitionEntry_t* PartitionManager_GetPartitionByAddr(const PartitionTable_t* ctx, uint32_t addr) {
    if (ctx == NULL) {
        return NULL;
    }

    for (uint32_t i = 0; i < ctx->header.entry_count; i++) {
        const PartitionEntry_t* entry = &ctx->entries[i];
        if (addr >= entry->start_addr && addr < entry->start_addr + entry->size) {
            return entry;
        }
    }
    return NULL;
}

/**
 * @brief 通过索引获取分区
 * @param[in] ctx 分区表上下文指针
 * @param[in] index 分区索引（0 ~ count-1）
 * @return const PartitionEntry_t* 分区信息指针，NULL表示索引无效
 */
const PartitionEntry_t* PartitionManager_GetPartitionByIndex(const PartitionTable_t* ctx, uint32_t index) {
    if (ctx == NULL || index >= ctx->header.entry_count) {
        return NULL;
    }
    return &ctx->entries[index];
}

/**
 * @brief 验证分区表完整性
 * @param[in] ctx 分区表上下文指针
 * @return PartitionStatus_t 验证结果
 */
PartitionStatus_t PartitionManager_ValidateTable(const PartitionTable_t* ctx) {
    if (ctx == NULL) {
        return PARTITION_ERROR_NOT_INITIALIZED;
    }

    /* 验证魔数 */
    if (ctx->header.magic != PARTITION_TABLE_MAGIC) {
        return PARTITION_ERROR_MAGIC;
    }

    /* 校验表头（只对表头字段计算CRC，不包含entries） */
    uint32_t header_size = (uint32_t)offsetof(PartitionTableHeader_t, crc);
    if (!CRC16_CCITT_Verify((const uint8_t*)&ctx->header, header_size, ctx->header.crc)) {
        return PARTITION_ERROR_CRC;
    }

    /*  对每个分区条目单独校验其 CRC（条目内 crc 字段除外） */
    if (ctx->header.entry_count > MAX_PARTITION_COUNT) {
        return PARTITION_ERROR_INVALID_PARAM;
    }

    for (uint32_t i = 0; i < ctx->header.entry_count; i++) {
        const PartitionEntry_t* entry = &ctx->entries[i];
        uint32_t entry_size = (uint32_t)offsetof(PartitionEntry_t, crc);
        if (!CRC16_CCITT_Verify((const uint8_t*)entry, entry_size, entry->crc)) {
            return PARTITION_ERROR_CRC;
        }
    }

    /* CRC 验证后再进行内容合法性验证（重叠、地址范围等） */
    return validate_partition_table_content(ctx);
}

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
PartitionStatus_t PartitionTable_CopyToEntry(uint32_t index,
    const void* source_data,
    size_t data_size) {
    // 基础参数校验
    if (index >= PARAMETER_NVRAM_COUNT) {
        return PARTITION_ERROR_INVALID_PARAM;
    }

    if (source_data == NULL) {
        return PARTITION_ERROR_INVALID_PARAM;
    }

    // 检查数据大小是否为结构体的整数倍
    size_t table_size = sizeof(PartitionTable_t);
    if (data_size == 0 || (data_size % table_size) != 0) {
        return PARTITION_ERROR_INVALID_SIZE;
    }

    // 计算需要拷贝的完整结构体个数
    size_t table_count = data_size / table_size;

    // 检查目标空间是否足够
    if ((index + table_count) > PARAMETER_NVRAM_COUNT) {
        return PARTITION_ERROR_TABLE_FULL;
    }

    memcpy(&g_partition_table[index], source_data, data_size);

    return PARTITION_SUCCESS;
}

/**
 * @brief 根据设备ID查找已加载的分区表
 */
const PartitionTable_t* PartitionManager_GetTableByDeviceId(uint32_t device_id)
{
    for (uint32_t i = 0; i < PARAMETER_NVRAM_COUNT; i++) {
        /* 跳过未初始化或魔数不匹配的表 */
        if (g_partition_table[i].header.magic != PARTITION_TABLE_MAGIC) {
            continue;
        }

        if (g_partition_table[i].header.device_id == device_id) {
            if (PartitionManager_ValidateTable(&g_partition_table[i]) == PARTITION_SUCCESS) {
                return &g_partition_table[i];
            }
        }
    }

    return NULL;
}


/**
 * @brief 获取指定设备的存储器类型
 */
StorageType_t Flash_GetStorageType(uint8_t device_id)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return STORAGE_TYPE_MAX;
    }

    const PartitionTable_t* table = PartitionManager_GetTableByDeviceId(device_id);
    if (table == NULL) {
        return STORAGE_TYPE_MAX;
    }

    switch (table->header.storage_type) {
    case 0:
        return STORAGE_TYPE_FLASH;
    case 1:
        return STORAGE_TYPE_EEPROM;
    case 2:
        return STORAGE_TYPE_FRAM;
    default:
        return STORAGE_TYPE_MAX;
    }
}
/**
 * @brief 获取指定设备的扇区大小
 */
uint32_t Flash_GetSectorSize(uint8_t device_id)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return 0;
    }

    const PartitionTable_t* table = PartitionManager_GetTableByDeviceId(device_id);
    if (table == NULL) {
        return 0;
    }

    return table->header.sector_size;
}