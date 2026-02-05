/**
 * @file main.c
 * @brief Flash库测试主程序
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2025-12-29
 *
 * @details 该文件包含Flash库的测试代码和示例用法。
 *
 * 修改历史:
 * - 2025-12-29 王洲洋 初版创建
 */

#include "example.h"
#include "flash_config.h"
#include <string.h>

// 模拟 Flash 存储区域：二维数组，便于分扇区查看
#define SECTOR_COUNT 10      /**< 扇区数量 */
#define SECTOR_SIZE 4096     /**< 每个扇区大小（字节） */
static uint8_t flash_memory1[SECTOR_COUNT][SECTOR_SIZE];  /**< 设备1模拟存储数组 */
static uint8_t flash_memory2[SECTOR_COUNT][SECTOR_SIZE];  /**< 设备2模拟存储数组 */

/**
 * @brief 第一组硬件操作函数 - 擦除
 */
FLASH_Status FlashOps1_Erase(uint32_t addr, uint32_t size, void* user_data) {
    // 计算起始扇区和结束扇区
    uint32_t start_sector = addr / SECTOR_SIZE;
    uint32_t end_sector = (addr + size - 1) / SECTOR_SIZE;

    if (start_sector >= SECTOR_COUNT || end_sector >= SECTOR_COUNT) {
        return FLASH_ERROR_INVALID_PARAM;
    }

    // 擦除扇区，设置为 0xFF
    for (uint32_t sector = start_sector; sector <= end_sector; sector++) {
        memset(flash_memory1[sector], 0xFF, SECTOR_SIZE);
    }

    return FLASH_COMPLETE;
}

/**
 * @brief 第一组硬件操作函数 - 写入
 */
FLASH_Status FlashOps1_Write(uint32_t addr, const void* data, uint32_t size, void* user_data) {
    uint32_t remaining = size;
    uint32_t offset = 0;

    //因为是简易读写函数，并没有存储实体，所以将传入地址强制合法化了
    addr %= 0x10000;

    while (remaining > 0) {
        uint32_t sector = (addr + offset) / SECTOR_SIZE;
        uint32_t sector_offset = (addr + offset) % SECTOR_SIZE;
        uint32_t copy_size = (remaining < (SECTOR_SIZE - sector_offset)) ? remaining : (SECTOR_SIZE - sector_offset);

        if (sector >= SECTOR_COUNT) {
            return FLASH_ERROR_INVALID_PARAM;
        }

        memcpy(&flash_memory1[sector][sector_offset], (const uint8_t*)data + offset, copy_size);
        offset += copy_size;
        remaining -= copy_size;
    }

    return FLASH_COMPLETE;
}

FLASH_Status FlashOps1_Read(uint32_t addr, void* buffer, uint32_t size, void* user_data) {
    uint32_t remaining = size;
    uint32_t offset = 0;
    
    //因为是简易读写函数，并没有存储实体，所以将传入地址强制合法化了
    addr %= 0x10000;

    while (remaining > 0) {
        uint32_t sector = (addr + offset) / SECTOR_SIZE;
        uint32_t sector_offset = (addr + offset) % SECTOR_SIZE;
        uint32_t copy_size = (remaining < (SECTOR_SIZE - sector_offset)) ? remaining : (SECTOR_SIZE - sector_offset);
        
        if (sector >= SECTOR_COUNT) {
            return FLASH_ERROR_INVALID_PARAM;
        }
        
        memcpy((uint8_t*)buffer + offset, &flash_memory1[sector][sector_offset], copy_size);
        offset += copy_size;
        remaining -= copy_size;
    }
    
    return FLASH_COMPLETE;
}

uint32_t FlashOps1_GetTick(void) {
    // 模拟时间戳
    static uint32_t tick = 0;
    return tick++;
}

FLASH_Status FlashOps1_Init(void* user_data) {
    // 初始化存储区域
    memset(flash_memory1, 0xFF, sizeof(flash_memory1));
    return FLASH_COMPLETE;
}

void FlashOps1_Deinit(void* user_data) {
    // 反初始化
}

void FlashOps1_LogOutput(uint8_t level, const char* message, void* user_data) {
    // 日志输出
    // printf("[LOG %d]: %s\n", level, message);
}

// 第二组硬件操作函数（FlashOps2）
FLASH_Status FlashOps2_Erase(uint32_t addr, uint32_t size, void* user_data) {
    // 计算起始扇区和结束扇区
    uint32_t start_sector = addr / SECTOR_SIZE;
    uint32_t end_sector = (addr + size - 1) / SECTOR_SIZE;
    
    if (start_sector >= SECTOR_COUNT || end_sector >= SECTOR_COUNT) {
        return FLASH_ERROR_INVALID_PARAM;
    }
    
    // 擦除扇区，设置为 0xFF
    for (uint32_t sector = start_sector; sector <= end_sector; sector++) {
        memset(flash_memory2[sector], 0xFF, SECTOR_SIZE);
    }
    
    return FLASH_COMPLETE;
}

FLASH_Status FlashOps2_Write(uint32_t addr, const void* data, uint32_t size, void* user_data) {
    uint32_t remaining = size;
    uint32_t offset = 0;
    
    while (remaining > 0) {
        uint32_t sector = (addr + offset) / SECTOR_SIZE;
        uint32_t sector_offset = (addr + offset) % SECTOR_SIZE;
        uint32_t copy_size = (remaining < (SECTOR_SIZE - sector_offset)) ? remaining : (SECTOR_SIZE - sector_offset);
        
        if (sector >= SECTOR_COUNT) {
            return FLASH_ERROR_INVALID_PARAM;
        }
        
        memcpy(&flash_memory2[sector][sector_offset], (const uint8_t*)data + offset, copy_size);
        offset += copy_size;
        remaining -= copy_size;
    }
    
    return FLASH_COMPLETE;
}

FLASH_Status FlashOps2_Read(uint32_t addr, void* buffer, uint32_t size, void* user_data) {
    uint32_t remaining = size;
    uint32_t offset = 0;
    
    while (remaining > 0) {
        uint32_t sector = (addr + offset) / SECTOR_SIZE;
        uint32_t sector_offset = (addr + offset) % SECTOR_SIZE;
        uint32_t copy_size = (remaining < (SECTOR_SIZE - sector_offset)) ? remaining : (SECTOR_SIZE - sector_offset);
        
        if (sector >= SECTOR_COUNT) {
            return FLASH_ERROR_INVALID_PARAM;
        }
        
        memcpy((uint8_t*)buffer + offset, &flash_memory2[sector][sector_offset], copy_size);
        offset += copy_size;
        remaining -= copy_size;
    }
    
    return FLASH_COMPLETE;
}

uint32_t FlashOps2_GetTick(void) {
    // 模拟时间戳
    static uint32_t tick = 0;
    return tick++;
}

FLASH_Status FlashOps2_Init(void* user_data) {
    // 初始化存储区域
    memset(flash_memory2, 0xFF, sizeof(flash_memory2));
    return FLASH_COMPLETE;
}

void FlashOps2_Deinit(void* user_data) {
    // 反初始化
}

void FlashOps2_LogOutput(uint8_t level, const char* message, void* user_data) {
    // 日志输出
    // printf("[LOG %d]: %s\n", level, message);
}

#if defined(BOOT_MODE_ARG)
/* 存储器分区表数组 */
PartitionTable_t g_partition_tables[PARAMETER_NVRAM_COUNT] = {
    /* 存储器1 */
    {
        .header = {
            .magic = PARTITION_TABLE_MAGIC,
            .version = PARTITION_TABLE_VERSION,
            .entry_count = 2,
            .start_addr = 0x08000000,
            .end_addr = 0x080FFFFF,
            .sector_size = 4096,        // FLASH扇区大小
            .storage_type = 0,          // FLASH类型
            .device_id = 0,             // 对应 FlashEx_Operations_t.ID
            .crc = 0x190a                    // 待计算
        },
        .entries = {
            {
                .name = "Bootloader",
                .type = PARTITION_TYPE_BOOTLOADER,
                .attributes = PARTITION_ATTR_READ | PARTITION_ATTR_EXEC,
                .start_addr = 0x08000000,
                .size = 0x00010000,
                .data_checksum_type = CHECKSUM_TYPE_CRC32,    // Bootloader数据使用强校验
                .data_checksum_range = 0x00010000,
                .crc = 0x0333
            },
            {
                .name = "Application",
                .type = PARTITION_TYPE_APPLICATION,
                .attributes = PARTITION_ATTR_READ | PARTITION_ATTR_WRITE | PARTITION_ATTR_EXEC,
                .start_addr = 0x08010000,
                .size = 0x000F0000,
                .data_checksum_type = CHECKSUM_TYPE_CRC16,    // Application数据使用中等校验
                .data_checksum_range = 0x00010000,
                .crc = 0x320e
            }
        }
    },
    /* 存储器2 */
    {
        .header = {
            .magic = PARTITION_TABLE_MAGIC,
            .version = PARTITION_TABLE_VERSION,
            .entry_count = 1,
            .start_addr = 0x08100000,
            .end_addr = 0x0810FFFF,
            .sector_size = 4096,        // EEPROM扇区大小（如果有的话）
            .storage_type = 1,          // EEPROM类型
            .device_id = 1,             // 对应 FlashEx_Operations_t.ID
            .crc = 0xde0d                    // 待计算
        },
        .entries = {
            {
                .name = "Parameters",
                .type = PARTITION_TYPE_PARAMETERS,
                .attributes = PARTITION_ATTR_READ | PARTITION_ATTR_WRITE,
                .start_addr = 0x08100000,
                .size = 0x00010000,
                .data_checksum_type = CHECKSUM_TYPE_CRC16,    // Parameters数据使用CRC16校验
                .data_checksum_range = 0x00010000,
                .crc = 0x87f6
            },
            {
                .name = "Backup",
                .type = PARTITION_TYPE_PARAMETERS,
                .attributes = PARTITION_ATTR_READ | PARTITION_ATTR_WRITE,
                .start_addr = 0x08200000,
                .size = 0x00020000,
                .data_checksum_type = CHECKSUM_TYPE_NONE,     // Backup分区数据不进行校验
                .data_checksum_range = 0x00010000,
                .crc = 0
            }
        }
    }
 };

void main(void) {
    // 定义所有Flash设备操作结构体数组
    FlashEx_Operations_t flash_operations[] = {
        // 注册 Flash 设备 0
        {
            .ID = 0,
            .Erase = FlashOps1_Erase,
            .Write = FlashOps1_Write,
            .Read = FlashOps1_Read,
            .GetTick = FlashOps1_GetTick,
            .Init = FlashOps1_Init,
            .Deinit = FlashOps1_Deinit,
            .CheckEmergency = NULL,
            .LogOutput = FlashOps1_LogOutput,
            .user_data = NULL
        },
        // 注册 Flash 设备 1
        {
            .ID = 1,
            .Erase = FlashOps2_Erase,
            .Write = FlashOps2_Write,
            .Read = FlashOps2_Read,
            .GetTick = FlashOps2_GetTick,
            .Init = FlashOps2_Init,
            .Deinit = FlashOps2_Deinit,
            .CheckEmergency = NULL,
            .LogOutput = FlashOps2_LogOutput,
            .user_data = NULL
        }
    };

    //初始化一个flash磨损结构体
    WearLevelingConfig_t wearleveling_config[] =
    {
        //磨损方案一
        {
            .block_size = 4096,
            .erase_counts = 10,
            .ID = 0,
            .max_erase_count = 100,
            .start_address = 0x08004000,
            .total_blocks = 3
        },
        //磨损方案二
        {
            .block_size = 8192,
            .erase_counts = 5,
            .ID = 1,
            .max_erase_count = 50,
            .start_address = 0x08000000,
            .total_blocks = 10
        }
    };

    // 注册所有Flash设备
    FlashCN_OpInit(flash_operations, sizeof(flash_operations) / sizeof(FlashEx_Operations_t));

    // 存储区信息初始化
    FlashCN_Init(g_partition_tables, PARAMETER_NVRAM_COUNT);

    // 测试用例：演示不同存储类型的写入特性
    uint8_t write_data[100];
    for (uint8_t i = 0; i < 100; i++) {
        write_data[i] = i + 1;
    }

    // FLASH类型存储测试（设备0）
    // FLASH需要先擦除再写入
    FlashCN_EraseData(0, 0, 4096);  // 擦除一个扇区
    FlashCN_WriteData(0, 0, write_data, 100);

    // EEPROM类型存储测试（设备1）
    // EEPROM可以直接写入，无需擦除
    FlashCN_WriteData(1, 0, write_data, 100);

    // 读取并验证数据
    uint8_t read_data[100];

    // 验证FLASH设备数据
    FlashCN_ReadData(0, 0, read_data, 100);

    // 验证EEPROM设备数据
    FlashCN_ReadData(1, 0, read_data, 100);

    //初始化磨损方案
    WearLeveling_Init(wearleveling_config);

    for (uint8_t i = 0; i < 100; i++) {
        uint32_t addr;
        WearLeveling_SelectBlock(0, sizeof(write_data), &addr);
        addr = WearLeveling_GetBlockAddress(0, addr);
        FlashCN_EraseData(0, addr, 4096);  // 擦除一个扇区
        FlashCN_WriteData(0, addr, write_data, 100);
    }
 }
#elif defined(BOOT_MODE_RECOVERY)

#endif

