/**
* 文件名称: flash.c
* 作者: 王洲洋
* 邮箱: Wzy503127902@163.com
* 创建日期: 2025-12-29
* 文件描述:falsh库的函数定义
* 版本号:	V1.0
* 修改历史:
* - 2025-12-29 王洲洋 初版
*/
/**
* @file flash.c
* @brief Flash存储管理 - 用户接口实现
*/

#include "flash_comprehensive_nano.h"
#include <string.h>

/* 初始化状态 */
static Flash_InitStatus_t g_init_status = {
    /* 初始化标志 */
    .is_initialized = false,
    /* 分区结构头地址 */
    .table_source = 0,
    /* 载入次数，每成功载入一个设备算一次*/
    .loaded_count = 0
};

/*********************************************************************
* BOOT_MODE_ARG 模式实现
**********************************************************************/

#if defined(BOOT_MODE_ARG)

Flash_InitResult_t Flash_Init_Advanced(const PartitionTable_t* user_tables,
    uint32_t table_count) {
    /* 参数校验 */
    if (user_tables == NULL || table_count == 0 ||
        table_count > PARAMETER_NVRAM_COUNT) {
        return FLASH_INIT_ERROR_INVALID_MODE;
    }

    uint32_t success_count = 0;
    PartitionStatus_t res;

    /* 逐个拷贝分区表 */
    for (uint32_t i = 0; i < table_count; i++) {
        /* CRC校验 用户直接赋值传入则不需要CRC校验*/
        //if (CRC16_CCITT_Verify(&user_tables[i], sizeof(PartitionTable_t), user_tables[i].header.crc))
        //    continue;

        res = PartitionTable_CopyToEntry(i, &user_tables[i], sizeof(PartitionTable_t));
        if (res == PARTITION_SUCCESS)
            success_count++;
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

/*********************************************************************
* BOOT_MODE_MEMEORY 模式实现
**********************************************************************/

#elif defined(BOOT_MODE_MEMEORY)

Flash_InitResult_t Flash_Init_Advanced(void) {
    /* 获取Flash操作函数
    *从内存启动必须先初始化PARTITION_TABLE_BASE_OPID
    *对应的非易失存储区操作函数用以保证从存储区读取数据
    */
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
    if (read_status != FLASH_COMPLETE)
        return read_status;

    for (uint32_t i = 0; i < PARAMETER_NVRAM_COUNT; i++) {
        if (CRC16_CCITT_Verify(&temp_table[i], sizeof(PartitionTable_t), temp_table[i].header.crc))
            continue;

        /* 拷贝到静态存储区 */
        copy_status = PartitionTable_CopyToEntry(i, &temp_table[i], sizeof(PartitionTable_t));
        if (copy_status == PARTITION_SUCCESS)
            success_count++;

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

#endif /* BOOT_MODE_RECOVERY */

const Flash_InitStatus_t* Flash_GetInitStatus(void) {
    return &g_init_status;
}


/*********************************************************************
* 接收用户的flash操作函数指针的接口函数
**********************************************************************/
Flash_InitResult_t Flash_RegisterFlashOperations(const FlashEx_Operations_t* ops) {
    // 参数校验
    if (ops == NULL || ops->ID >= PARAMETER_NVRAM_COUNT) {
        return FLASH_INIT_ERROR_INVALID_MODE;
    }

    // 注册操作集
    FLASH_Status status = FlashEx_RegisterDevice(ops);
    if (status != FLASH_COMPLETE) {
        return FLASH_INIT_ERROR_INVALID_MODE;
    }

    return FLASH_INIT_SUCCESS;
}
