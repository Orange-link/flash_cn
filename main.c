#include "example.h"
#include "flash_config.h"
#include <string.h>


// 模拟 Flash 存储区域：二维数组，便于分扇区查看
#define SECTOR_COUNT 10      // 扇区数量
#define SECTOR_SIZE 4096     // 每个扇区大小（字节）
static uint8_t flash_memory1[SECTOR_COUNT][SECTOR_SIZE];  // 设备1模拟存储数组
static uint8_t flash_memory2[SECTOR_COUNT][SECTOR_SIZE];  // 设备2模拟存储数组

// 第一组硬件操作函数（FlashOps1）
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

FLASH_Status FlashOps1_Write(uint32_t addr, const void* data, uint32_t size, void* user_data) {
    uint32_t remaining = size;
    uint32_t offset = 0;
    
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
PartitionTable_t g_partition_tables[PARAMETER_NVRAM_COUNT] =  { 
    /* 存储器1 */
    {
        .header = {
            .magic = PARTITION_TABLE_MAGIC,
            .version = PARTITION_TABLE_VERSION,
            .entry_count = 2,
            .crc = 0, // 待计算
            .start_addr = 0x08000000,
            .end_addr = 0x080FFFFF
        },
        .entries = {
            {
                .name = "Bootloader",
                .type = PARTITION_TYPE_BOOTLOADER,
                .attributes = PARTITION_ATTR_READ | PARTITION_ATTR_EXEC,
                .start_addr = 0x08000000,
                .size = 0x00010000
            },
            {
                .name = "Application",
                .type = PARTITION_TYPE_APPLICATION,
                .attributes = PARTITION_ATTR_READ | PARTITION_ATTR_WRITE | PARTITION_ATTR_EXEC,
                .start_addr = 0x08010000,
                .size = 0x000F0000
            }
        }
    },
    /* 存储器2 */
    {
        .header = {
            .magic = PARTITION_TABLE_MAGIC,
            .version = PARTITION_TABLE_VERSION,
            .entry_count = 1,
            .crc = 0, // 待计算
            .start_addr = 0x08100000,
            .end_addr = 0x0810FFFF
        },
        .entries = {
            {
                .name = "Parameters",
                .type = PARTITION_TYPE_PARAMETERS,
                .attributes = PARTITION_ATTR_READ | PARTITION_ATTR_WRITE,
                .start_addr = 0x08100000,
                .size = 0x00010000
            },
            {
                .name = "Backup",
                .type = PARTITION_TYPE_PARAMETERS,
                .attributes = PARTITION_ATTR_READ | PARTITION_ATTR_WRITE,
                .start_addr = 0x08200000,
                .size = 0x00020000
            }
        }
    }
 };

 void main(void) {
    // 注册 Flash 设备 0
    FlashEx_Operations_t ops1 = {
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
    };
    FlashEx_RegisterDevice(&ops1);

    // 注册 Flash 设备 1
    FlashEx_Operations_t ops2 = {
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
    };
    FlashEx_RegisterDevice(&ops2);

    // 存储区信息初始化
    Flash_Init_Advanced(g_partition_tables, PARAMETER_NVRAM_COUNT);

    // 测试用例：向设备0写入1到100
    uint8_t write_data[100];
    for (uint8_t i = 0; i < 100; i++) {
        write_data[i] = i + 1;
    }
    FlashEx_WriteDevice(0, 0, write_data, 100);

    // 读取设备0的数据并验证
    uint8_t read_data[100];
    FlashEx_ReadDevice(0, 0, read_data, 100);
    // 验证读取的数据是否正确

    // 测试用例：向设备1写入1到100
    FlashEx_WriteDevice(1, 0, write_data, 100);

    // 读取设备1的数据并验证
    FlashEx_ReadDevice(1, 0, read_data, 100);
    // 验证读取的数据是否正确
 }
#elif defined(BOOT_MODE_RECOVERY)

#endif

