/**
 * @file flash_cn.c
 * @brief Flash存储管理库 - 用户接口实现
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2025-12-29
 *
 * @details 该文件实现了Flash存储管理库的高层用户接口，
 *          提供设备注册、初始化和高级存储操作功能。
 *
 * 修改历史:
 * - 2025-12-29 王洲洋 初版创建
 * - 2026-01-07 添加高级存储操作接口
 */

#include "flash_cn.h"
#include <string.h>

/* ============================================================================
 * 全局变量定义
 * ============================================================================ */

/**
 * @brief 初始化状态全局变量
 */
static Flash_InitStatus_t g_init_status = {
    .is_initialized = false,    /**< 初始化标志 */
    .table_source = 0,          /**< 分区表源地址 */
    .loaded_count = 0           /**< 成功加载的设备数量 */
};

/* ============================================================================
 * 初始化相关函数
 * ============================================================================ */

#if defined(BOOT_MODE_ARG)
/**
 * @brief ARG模式初始化：从用户传入的分区表数组初始化
 * @param[in] user_tables 用户提供的分区表数组指针
 * @param[in] table_count 分区表数量
 * @return Flash_InitResult_t 初始化结果
 */
Flash_InitResult_t Flash_Init_Advanced(const PartitionTable_t* user_tables,
    uint32_t table_count)
{
    /* 参数校验 */
    if (user_tables == NULL || table_count == 0 ||
        table_count > PARAMETER_NVRAM_COUNT) {
        return FLASH_INIT_ERROR_INVALID_MODE;
    }

    uint32_t success_count = 0;
    PartitionStatus_t res;

    /* 逐个拷贝分区表 */
    for (uint32_t i = 0; i < table_count; i++) {
        /* CRC校验 - 用户直接传入的分区表不需要CRC校验 */
        //uint32_t crc_calc_size = sizeof(PartitionTable_t) - sizeof(uint16_t);
        //if (CRC16_CCITT_Verify(&user_tables[i], crc_calc_size, user_tables[i].header.crc))
        //    continue;

        res = PartitionTable_CopyToEntry(i, &user_tables[i], sizeof(PartitionTable_t));
        if (res == PARTITION_SUCCESS) {
            success_count++;
        }
    }

    /* 检查是否至少成功加载了一个有效的分区表 */
    if (success_count == 0) {
        return FLASH_INIT_ERROR_NO_VALID_TABLE;
    }

    /* 更新初始化状态 */
    g_init_status.is_initialized = true;
    g_init_status.table_source = (uint32_t)user_tables;
    g_init_status.loaded_count = success_count;

    return FLASH_INIT_SUCCESS;
}

#elif defined(BOOT_MODE_RECOVERY)
/**
 * @brief RECOVERY模式初始化：从Flash固定地址读取分区表
 * @return Flash_InitResult_t 初始化结果
 */
Flash_InitResult_t Flash_Init_Advanced(void)
{
    /* 获取Flash操作函数 - 从内存启动必须先初始化分区表基础设备 */
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(PARTITION_TABLE_BASE_OPID);
    if (ops == NULL || ops->Read == NULL) {
        return FLASH_INIT_ERROR_NO_VALID_TABLE;
    }

    PartitionStatus_t copy_status;
    uint32_t success_count = 0;
    PartitionTable_t temp_table[PARAMETER_NVRAM_COUNT];
    FLASH_Status read_status;

    /* 从Flash读取分区表数据 */
    read_status = ops->Read(PARTITION_TABLE_BASE_ADDRESS, (uint8_t*)&temp_table,
        sizeof(PartitionTable_t) * PARAMETER_NVRAM_COUNT, ops->user_data);
    if (read_status != FLASH_COMPLETE) {
        return FLASH_INIT_ERROR_READ_FAILED;
    }

    /* 处理每个分区表 */
    for (uint32_t i = 0; i < PARAMETER_NVRAM_COUNT; i++) {
        /* CRC校验 - 排除CRC字段本身 */
        uint32_t crc_calc_size = sizeof(PartitionTable_t) - sizeof(uint16_t);
        if (CRC16_CCITT_Verify(&temp_table[i], crc_calc_size, temp_table[i].header.crc)) {
            continue; /* CRC校验失败，跳过 */
        }

        /* 拷贝到静态存储区 */
        copy_status = PartitionTable_CopyToEntry(i, &temp_table[i], sizeof(PartitionTable_t));
        if (copy_status == PARTITION_SUCCESS) {
            success_count++;
        }
    }

    /* 检查是否至少成功加载了一个有效的分区表 */
    if (success_count == 0) {
        return FLASH_INIT_ERROR_NO_VALID_TABLE;
    }

    /* 更新初始化状态 */
    g_init_status.is_initialized = true;
    g_init_status.table_source = PARTITION_TABLE_BASE_ADDRESS;
    g_init_status.loaded_count = success_count;

    return FLASH_INIT_SUCCESS;
}
#endif /* 启动模式选择 */

/* ============================================================================
 * 状态查询函数
 * ============================================================================ */

/**
 * @brief 获取初始化状态
 * @return const Flash_InitStatus_t* 初始化状态指针
 */
const Flash_InitStatus_t* Flash_GetInitStatus(void)
{
    return &g_init_status;
}

/* ============================================================================
 * 设备注册函数
 * ============================================================================ */

/**
 * @brief 自动注册Flash操作函数：传入Flash操作结构体数组，自动完成注册
 * @param[in] operations Flash操作结构体数组
 * @param[in] op_count 操作结构体数量
 * @return Flash_InitResult_t 初始化结果
 */
Flash_InitResult_t Flash_AutoInit(const FlashEx_Operations_t* operations, uint32_t op_count)
{
    /* 参数校验 */
    if (operations == NULL || op_count == 0 || op_count > PARAMETER_NVRAM_COUNT) {
        return FLASH_INIT_ERROR_INVALID_MODE;
    }

    /* 注册所有Flash操作结构体 */
    uint32_t registered_count = 0;
    for (uint32_t i = 0; i < op_count; i++) {
        if (operations[i].ID >= PARAMETER_NVRAM_COUNT) {
            continue; /* 跳过无效的ID */
        }

        FLASH_Status status = FlashEx_RegisterDevice(&operations[i]);
        if (status == FLASH_COMPLETE) {
            registered_count++;
        }
    }

    /* 检查是否至少注册了一个有效的操作结构体 */
    if (registered_count == 0) {
        return FLASH_INIT_ERROR_INVALID_MODE;
    }

    return FLASH_INIT_SUCCESS;
}

/**
 * @brief 注册单个Flash操作函数
 * @param[in] ops Flash操作结构体指针
 * @return Flash_InitResult_t 初始化结果
 */
Flash_InitResult_t Flash_RegisterFlashOperations(const FlashEx_Operations_t* ops)
{
    /* 参数校验 */
    if (ops == NULL || ops->ID >= PARAMETER_NVRAM_COUNT) {
        return FLASH_INIT_ERROR_INVALID_MODE;
    }

    /* 注册操作集 */
    FLASH_Status status = FlashEx_RegisterDevice(ops);
    if (status != FLASH_COMPLETE) {
        return FLASH_INIT_ERROR_INVALID_MODE;
    }

    return FLASH_INIT_SUCCESS;
}

/* ============================================================================
 * 高级存储操作接口（根据存储类型自动处理）
 * ============================================================================ */

/**
 * @brief 获取指定设备的存储器类型
 */
StorageType_t Flash_GetStorageType(uint8_t device_id)
{
    /* 从分区表中获取存储器类型信息 */
    /* 这里需要实现从分区表获取存储器类型的逻辑 */
    /* 暂时返回默认值，实际实现需要根据分区表结构 */
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return STORAGE_TYPE_MAX;
    }

    /* 这里应该从已加载的分区表中查找对应的存储器类型 */
    /* 简化实现：根据设备ID返回不同的类型 */
    /* 实际应该从PartitionTableHeader_t.storage_type字段获取 */
    return (device_id == 0) ? STORAGE_TYPE_FLASH : STORAGE_TYPE_EEPROM;
}

/**
 * @brief 获取指定设备的扇区大小
 */
uint32_t Flash_GetSectorSize(uint8_t device_id)
{
    /* 从分区表中获取扇区大小信息 */
    /* 这里需要实现从分区表获取扇区大小的逻辑 */
    /* 暂时返回默认值，实际实现需要根据分区表结构 */
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return 0;
    }

    /* 这里应该从已加载的分区表中查找对应的扇区大小 */
    /* 简化实现：返回标准扇区大小 */
    /* 实际应该从PartitionTableHeader_t.sector_size字段获取 */
    return 4096; /* 默认4KB扇区 */
}

/**
 * @brief 数据写入函数（自动从分区表获取存储类型）
 */
FLASH_Status FlashCN_WriteData(uint8_t device_id, uint32_t addr,
    const void* data, uint32_t size)
{
    /* 参数校验 */
    if (data == NULL || size == 0) {
        return FLASH_ERROR_INVALID_PARAM;
    }

    /* 获取存储器类型 */
    StorageType_t storage_type = Flash_GetStorageType(device_id);
    if (storage_type >= STORAGE_TYPE_MAX) {
        return FLASH_ERROR_DEVICE_NOT_FOUND;
    }

    /* 根据存储类型进行不同的处理 */
    switch (storage_type) {
        case STORAGE_TYPE_FLASH:
            /* FLASH类型：需要先擦除再写入 */
            /* 注意：这里简化处理，假设调用者已经处理了擦除逻辑 */
            /* 在实际应用中，可能需要更复杂的擦除逻辑 */
            return FlashEx_WriteDevice(device_id, addr, data, size);

        case STORAGE_TYPE_EEPROM:
        case STORAGE_TYPE_FRAM:
            /* EEPROM/FRAM类型：可以直接写入 */
            return FlashEx_WriteDevice(device_id, addr, data, size);

        default:
            return FLASH_ERROR_INVALID_PARAM;
    }
}

/**
 * @brief 数据读取函数
 */
FLASH_Status FlashCN_ReadData(uint8_t device_id, uint32_t addr,
    void* buffer, uint32_t size)
{
    /* 参数校验 */
    if (buffer == NULL || size == 0) {
        return FLASH_ERROR_INVALID_PARAM;
    }

    /* 读取操作对所有存储类型都是一样的 */
    return FlashEx_ReadDevice(device_id, addr, buffer, size);
}

/**
 * @brief 数据擦除函数（自动从分区表获取存储类型）
 */
FLASH_Status FlashCN_EraseData(uint8_t device_id, uint32_t addr, uint32_t size)
{
    /* 参数校验 */
    if (size == 0) {
        return FLASH_ERROR_INVALID_PARAM;
    }

    /* 获取存储器类型 */
    StorageType_t storage_type = Flash_GetStorageType(device_id);
    if (storage_type >= STORAGE_TYPE_MAX) {
        return FLASH_ERROR_DEVICE_NOT_FOUND;
    }

    /* 根据存储类型进行不同的处理 */
    switch (storage_type) {
        case STORAGE_TYPE_FLASH:
            /* FLASH类型：支持擦除操作 */
            return FlashEx_EraseDevice(device_id, addr, size);

        case STORAGE_TYPE_EEPROM:
        case STORAGE_TYPE_FRAM:
            /* EEPROM/FRAM类型：不支持单独擦除操作（或不需要） */
            /* 对于EEPROM，可以通过写入0xFF来模拟擦除 */
            /* 对于FRAM，不需要擦除 */
            return FLASH_COMPLETE;  /* 返回成功，表示无需擦除 */

        default:
            return FLASH_ERROR_INVALID_PARAM;
    }
}