/**
 * @file flash_wear_leveling.c
 * @brief Flash磨损均衡模块实现
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2026-01-07
 *
 * @details Flash磨损均衡模块实现，提供均匀分布擦写操作以延长Flash寿命。
 * 
 * 修改历史:
 * - 2026-01-07 王洲洋 初版创建
 * - 2026-01-09 添加最大擦除次数限制功能，优化整体结构
 * - 2026-02-05 增加地址获取函数
 */
#include "flash_wear_leveling.h"

#ifdef ENABLE_WEAR_LEVELING
#include "flash_exapi.h"
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * 全局变量定义
 * ============================================================================ */

/**
 * @brief 磨损均衡配置数组，记录磨损均衡的配置方案信息
 */
static WearLevelingConfig_t g_wear_leveling_configs[WEAR_LEVELING_COUNT];

/**
 * @brief 磨损均衡初始化状态数组
 */
static bool g_wear_leveling_initialized[WEAR_LEVELING_COUNT] = {false};

#if WEAR_LEVELING_LEVEL == WEAR_LEVELING_LEVEL_LIGHT
/**
 * @brief 当前块索引数组，轻量化模式下用于标记下一个写入块的位置
 */
static uint32_t g_current_block_index[WEAR_LEVELING_COUNT] = {0};
#endif

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
/**
 * @brief 块信息指针数组，全面管理模式下动态分配，记录每块的擦除次数、访问时间和坏块标志
 */
static WearLevelingBlockInfo_t* g_wear_leveling_blocks[WEAR_LEVELING_COUNT] = {NULL};
#endif

/* ============================================================================
 * 静态函数声明
 * ============================================================================ */

/**
 * @brief 验证配置参数
 * @param device_id 设备ID
 * @param config 配置参数
 * @return bool true-有效，false-无效
 */
static bool WearLeveling_ValidateConfig(uint8_t device_id, const WearLevelingConfig_t* config);

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
/**
 * @brief 找到擦除计数最少的块
 * @param device_id 设备ID
 * @param required_blocks 需要的块数
 * @return uint32_t 选中的块索引，失败返回UINT32_MAX
 */
static uint32_t WearLeveling_FindLeastWornBlock(uint8_t device_id, uint32_t required_blocks);

/**
 * @brief 计算保存状态所需的空间大小
 * @param device_id 设备ID
 * @return uint32_t 所需空间大小（字节）
 */
static uint32_t WearLeveling_CalculateStateSize(uint8_t device_id);

/**
 * @brief 打包状态数据到缓冲区
 * @param device_id 设备ID
 * @param buffer 输出缓冲区
 * @param buffer_size 缓冲区大小
 * @return bool true-成功，false-失败
 */
static bool WearLeveling_PackState(uint8_t device_id, uint8_t* buffer, uint32_t buffer_size);

/**
 * @brief 从缓冲区解包状态数据
 * @param device_id 设备ID
 * @param buffer 输入缓冲区
 * @param buffer_size 缓冲区大小
 * @return bool true-成功，false-失败
 */
static bool WearLeveling_UnpackState(uint8_t device_id, const uint8_t* buffer, uint32_t buffer_size);
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/*********************************************************************
 * 函数实现
 **********************************************************************/

/**
 * @brief 初始化磨损均衡模块
 */
WearLevelingStatus_t WearLeveling_Init(const WearLevelingConfig_t* config)
{
    //判断是否为空结构体
    if (config == NULL) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    //判断解决方案是否有效
    if (config->ID >= WEAR_LEVELING_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    //判断参数合法性
    if (!WearLeveling_ValidateConfig(config->ID, config)) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }
    
    //如果已初始化，先反初始化
    if (g_wear_leveling_initialized[config->ID]) {
        WearLeveling_Deinit(config->ID);
    }

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
    // 分配内存存储块信息
    g_wear_leveling_blocks[config->ID] = (WearLevelingBlockInfo_t*)malloc(
        config->total_blocks * sizeof(WearLevelingBlockInfo_t));
    if (g_wear_leveling_blocks[config->ID] == NULL) {
        return WEAR_LEVELING_ERROR_OUT_OF_MEMORY;
    }

    // 初始化块信息
    memset(g_wear_leveling_blocks[config->ID], 0, config->total_blocks * sizeof(WearLevelingBlockInfo_t));
#endif

    // 复制配置
    memcpy(&g_wear_leveling_configs[config->ID], config, sizeof(WearLevelingConfig_t));

    g_wear_leveling_initialized[config->ID] = true;

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
    // 若配置了持久化地址，尝试从 flash 恢复历史磨损数据；首次上电无有效数据时忽略失败
    if (config->state_addr != 0) {
        WearLeveling_LoadState(config->ID, config->state_addr);
    }
#endif

    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 反初始化磨损均衡模块
 */
WearLevelingStatus_t WearLeveling_Deinit(uint8_t id)
{
    if (id >= WEAR_LEVELING_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
    if (g_wear_leveling_blocks[id] != NULL) {
        free(g_wear_leveling_blocks[id]);
        g_wear_leveling_blocks[id] = NULL;
    }
#endif

    memset(&g_wear_leveling_configs[id], 0, sizeof(WearLevelingConfig_t));
    g_wear_leveling_initialized[id] = false;
    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 选择最适合写入的块
 */
WearLevelingStatus_t WearLeveling_SelectBlock(uint8_t id, uint32_t required_size, uint32_t* selected_block)
{
    if (id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    if (required_size == 0 || selected_block == NULL) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    // 计算需要的块数
    uint32_t required_blocks = (required_size + g_wear_leveling_configs[id].block_size - 1) /
                              g_wear_leveling_configs[id].block_size;

    if (required_blocks > g_wear_leveling_configs[id].total_blocks) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
    *selected_block = WearLeveling_FindLeastWornBlock(id, required_blocks);
#else
    // 轻量化模式：简单的轮询分配
    *selected_block = g_current_block_index[id];
    g_current_block_index[id] = (g_current_block_index[id] + required_blocks) %
                                      g_wear_leveling_configs[id].total_blocks;
#endif

    if (*selected_block == 0xFFFFFFFFU) {
        return WEAR_LEVELING_ERROR_BLOCK_NOT_FOUND;
    }

    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 选择最适合写入的地址
 */
WearLevelingStatus_t WearLeveling_SelectAddr(uint8_t id, uint32_t required_size, uint32_t* addr)
{
    // 输出参数校验
    if (addr == NULL) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    // 复用 SelectBlock 完成块选择（含 id 合法性、初始化状态、分配策略等完整校验）
    uint32_t selected_block = 0;
    WearLevelingStatus_t status = WearLeveling_SelectBlock(id, required_size, &selected_block);
    if (status != WEAR_LEVELING_SUCCESS) {
        return status;
    }

    // 将块序号换算为实际物理地址：起始地址 + 块序号 × 块大小
    *addr = g_wear_leveling_configs[id].start_address +
            selected_block * g_wear_leveling_configs[id].block_size;

    return WEAR_LEVELING_SUCCESS;
}
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
/**
 * @brief 更新块的擦除计数
 */
WearLevelingStatus_t WearLeveling_UpdateEraseCount(uint8_t device_id, uint32_t block_index)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    if (block_index >= g_wear_leveling_configs[device_id].total_blocks) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    uint32_t max_allowed = g_wear_leveling_configs[device_id].max_erase_count;
    if (max_allowed != 0 && g_wear_leveling_blocks[device_id][block_index].erase_count >= max_allowed) {
        return WEAR_LEVELING_ERROR_MAX_ERASE_EXCEEDED;
    }

    g_wear_leveling_blocks[device_id][block_index].erase_count++;

    // 记录当前时间戳，防止重启后丢失访问时序信息
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(
        g_wear_leveling_configs[device_id].flash_device_id);
    g_wear_leveling_blocks[device_id][block_index].last_access =
        (ops != NULL && ops->GetTick != NULL) ? ops->GetTick() : 0;

    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 获取块的擦除计数
 */
WearLevelingStatus_t WearLeveling_GetEraseCount(uint8_t device_id, uint32_t block_index, uint32_t* erase_count)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    if (block_index >= g_wear_leveling_configs[device_id].total_blocks || erase_count == NULL) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    *erase_count = g_wear_leveling_blocks[device_id][block_index].erase_count;
    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 标记块为坏块
 */
WearLevelingStatus_t WearLeveling_MarkBadBlock(uint8_t device_id, uint32_t block_index)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    if (block_index >= g_wear_leveling_configs[device_id].total_blocks) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    g_wear_leveling_blocks[device_id][block_index].is_bad = true;
    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 检查块是否为坏块
 */
WearLevelingStatus_t WearLeveling_IsBadBlock(uint8_t device_id, uint32_t block_index, bool* is_bad)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    if (block_index >= g_wear_leveling_configs[device_id].total_blocks || is_bad == NULL) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    *is_bad = g_wear_leveling_blocks[device_id][block_index].is_bad;
    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 获取磨损均衡统计信息
 */
WearLevelingStatus_t WearLeveling_GetStats(uint8_t device_id, uint32_t* total_blocks, uint32_t* bad_blocks,
                                           uint32_t* avg_erase_count, uint32_t* max_erase_count)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    if (total_blocks == NULL || bad_blocks == NULL ||
        avg_erase_count == NULL || max_erase_count == NULL) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    *total_blocks = g_wear_leveling_configs[device_id].total_blocks;
    *bad_blocks = 0;
    *avg_erase_count = 0;
    *max_erase_count = 0;

    uint32_t total_erase_count = 0;
    uint32_t valid_blocks = 0;

    for (uint32_t i = 0; i < g_wear_leveling_configs[device_id].total_blocks; i++) {
        if (g_wear_leveling_blocks[device_id][i].is_bad) {
            (*bad_blocks)++;
        } else {
            valid_blocks++;
            total_erase_count += g_wear_leveling_blocks[device_id][i].erase_count;
            if (g_wear_leveling_blocks[device_id][i].erase_count > *max_erase_count) {
                *max_erase_count = g_wear_leveling_blocks[device_id][i].erase_count;
            }
        }
    }

    if (valid_blocks > 0) {
        *avg_erase_count = total_erase_count / valid_blocks;
    }

    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 保存磨损均衡状态到flash
 */
WearLevelingStatus_t WearLeveling_SaveState(uint8_t device_id, uint32_t storage_addr)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    // 将内存中的磨损状态打包到缓冲区
    uint32_t state_size = WearLeveling_CalculateStateSize(device_id);
    uint8_t* buffer = (uint8_t*)malloc(state_size);
    if (buffer == NULL) {
        return WEAR_LEVELING_ERROR_OUT_OF_MEMORY;
    }

    if (!WearLeveling_PackState(device_id, buffer, state_size)) {
        free(buffer);
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    // 写入对应的 flash 设备（通过 flash_device_id 而非方案ID）
    FLASH_Status flash_status = FlashEx_WriteDevice(
        g_wear_leveling_configs[device_id].flash_device_id, storage_addr, buffer, state_size);
    free(buffer);

    if (flash_status != FLASH_COMPLETE) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 从flash加载磨损均衡状态
 */
WearLevelingStatus_t WearLeveling_LoadState(uint8_t device_id, uint32_t storage_addr)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    // 获取对应的 flash 设备ID
    uint8_t flash_id = g_wear_leveling_configs[device_id].flash_device_id;

    // 先读取状态头，校验魔术数、版本及块数是否与当前配置匹配
    WearLevelingStateHeader_t header;
    FLASH_Status flash_status = FlashEx_ReadDevice(flash_id, storage_addr, (uint8_t*)&header, sizeof(header));
    if (flash_status != FLASH_COMPLETE) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    // 验证魔术数、版本和块数，任一不符则视为无效或不兼容的历史数据
    if (header.magic != WEAR_LEVELING_STATE_MAGIC ||
        header.version != WEAR_LEVELING_STATE_VERSION ||
        header.total_blocks != g_wear_leveling_configs[device_id].total_blocks) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    // 读取完整状态数据并解包到内存块信息数组
    uint32_t state_size = WearLeveling_CalculateStateSize(device_id);
    uint8_t* buffer = (uint8_t*)malloc(state_size);
    if (buffer == NULL) {
        return WEAR_LEVELING_ERROR_OUT_OF_MEMORY;
    }

    flash_status = FlashEx_ReadDevice(flash_id, storage_addr, buffer, state_size);
    if (flash_status != FLASH_COMPLETE) {
        free(buffer);
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!WearLeveling_UnpackState(device_id, buffer, state_size)) {
        free(buffer);
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    free(buffer);
    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 全面管理模式：自动选块、擦除并写入数据
 */
WearLevelingStatus_t WearLeveling_Write(uint8_t id, const void* data, uint32_t size)
{
    // 参数校验
    if (id >= WEAR_LEVELING_COUNT || data == NULL || size == 0) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }
    if (!g_wear_leveling_initialized[id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    // 计算所需块数，找到磨损最低的可用块起始序号
    uint32_t required_blocks = (size + g_wear_leveling_configs[id].block_size - 1) /
                               g_wear_leveling_configs[id].block_size;
    uint32_t block_index = WearLeveling_FindLeastWornBlock(id, required_blocks);
    if (block_index == 0xFFFFFFFFU) {
        return WEAR_LEVELING_ERROR_BLOCK_NOT_FOUND;
    }

    // 计算目标物理地址和擦除范围
    uint8_t  flash_id   = g_wear_leveling_configs[id].flash_device_id;
    uint32_t write_addr = g_wear_leveling_configs[id].start_address +
                          block_index * g_wear_leveling_configs[id].block_size;
    uint32_t erase_size = required_blocks * g_wear_leveling_configs[id].block_size;

    // 擦除目标块区域
    FLASH_Status fst = FlashEx_EraseDevice(flash_id, write_addr, erase_size);
    if (fst != FLASH_COMPLETE) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    // 写入数据
    fst = FlashEx_WriteDevice(flash_id, write_addr, data, size);
    if (fst != FLASH_COMPLETE) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    // 逐块更新擦除计数与时间戳
    for (uint32_t i = 0; i < required_blocks; i++) {
        WearLeveling_UpdateEraseCount(id, block_index + i);
    }

    // 若配置了持久化地址，写入完成后自动保存状态，防止重启丢失磨损记录
    if (g_wear_leveling_configs[id].state_addr != 0) {
        WearLeveling_SaveState(id, g_wear_leveling_configs[id].state_addr);
    }

    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 全面管理模式：从指定块读取数据
 */
WearLevelingStatus_t WearLeveling_Read(uint8_t id, uint32_t block_index, void* buffer, uint32_t size)
{
    // 参数校验
    if (id >= WEAR_LEVELING_COUNT || buffer == NULL || size == 0) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }
    if (!g_wear_leveling_initialized[id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }
    if (block_index >= g_wear_leveling_configs[id].total_blocks) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    // 计算块起始地址并读取
    uint8_t  flash_id  = g_wear_leveling_configs[id].flash_device_id;
    uint32_t read_addr = g_wear_leveling_configs[id].start_address +
                         block_index * g_wear_leveling_configs[id].block_size;

    FLASH_Status fst = FlashEx_ReadDevice(flash_id, read_addr, buffer, size);
    if (fst != FLASH_COMPLETE) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    return WEAR_LEVELING_SUCCESS;
}
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/*********************************************************************
 * 静态函数实现
 **********************************************************************/

/**
 * @brief 验证配置参数
 */
static bool WearLeveling_ValidateConfig(uint8_t device_id, const WearLevelingConfig_t* config)
{
    //大小检验
    if (config->block_size == 0 || config->total_blocks == 0) {
        return false;
    }
    return true;
}

/**
 * @brief 计算块索引对应的地址
 */
uint32_t WearLeveling_GetBlockAddress(uint8_t device_id, uint32_t required_size, uint32_t *block_index)
{
    WearLeveling_SelectBlock(device_id, required_size, block_index);
    *block_index =  g_wear_leveling_configs[device_id].start_address + *block_index * g_wear_leveling_configs[device_id].block_size;
    return WEAR_LEVELING_SUCCESS;
}

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
/**
 * @brief 找到擦除计数最少的块
 */
static uint32_t WearLeveling_FindLeastWornBlock(uint8_t device_id, uint32_t required_blocks)
{
    uint32_t min_erase_count = 0xFFFFFFFFU;
    uint32_t selected_block = 0xFFFFFFFFU;

    for (uint32_t i = 0; i < g_wear_leveling_configs[device_id].total_blocks; i++) {
        if (!g_wear_leveling_blocks[device_id][i].is_bad &&
            g_wear_leveling_blocks[device_id][i].erase_count < min_erase_count) {
            min_erase_count = g_wear_leveling_blocks[device_id][i].erase_count;
            selected_block = i;
        }
    }

    return selected_block;
}

/**
 * @brief 计算保存状态所需的空间大小
 */
static uint32_t WearLeveling_CalculateStateSize(uint8_t device_id)
{
    uint32_t total_blocks = g_wear_leveling_configs[device_id].total_blocks;
    uint32_t erase_data_size = total_blocks * sizeof(uint32_t);  // 每个块的擦除计数
    uint32_t bad_block_bitmap_size = (total_blocks + 7) / 8;     // 坏块位图

    return sizeof(WearLevelingStateHeader_t) + erase_data_size + bad_block_bitmap_size;
}

/**
 * @brief 打包状态数据到缓冲区
 */
static bool WearLeveling_PackState(uint8_t device_id, uint8_t* buffer, uint32_t buffer_size)
{
    uint32_t total_blocks = g_wear_leveling_configs[device_id].total_blocks;
    uint32_t erase_data_size = total_blocks * sizeof(uint32_t);
    uint32_t bad_block_bitmap_size = (total_blocks + 7) / 8;
    uint32_t expected_size = sizeof(WearLevelingStateHeader_t) + erase_data_size + bad_block_bitmap_size;

    if (buffer_size < expected_size) {
        return false;
    }

    WearLevelingStateHeader_t* header = (WearLevelingStateHeader_t*)buffer;
    header->magic = WEAR_LEVELING_STATE_MAGIC;
    header->version = WEAR_LEVELING_STATE_VERSION;
    header->total_blocks = total_blocks;
    header->bad_block_count = 0;
    header->erase_data_size = erase_data_size;

    // 打包擦除计数数据
    uint32_t* erase_counts = (uint32_t*)(buffer + sizeof(WearLevelingStateHeader_t));
    uint8_t* bad_block_bitmap = (uint8_t*)(buffer + sizeof(WearLevelingStateHeader_t) + erase_data_size);

    for (uint32_t i = 0; i < total_blocks; i++) {
        erase_counts[i] = g_wear_leveling_blocks[device_id][i].erase_count;
        if (g_wear_leveling_blocks[device_id][i].is_bad) {
            bad_block_bitmap[i / 8] |= (1 << (i % 8));
            header->bad_block_count++;
        }
    }

    return true;
}

/**
 * @brief 从缓冲区解包状态数据
 */
static bool WearLeveling_UnpackState(uint8_t device_id, const uint8_t* buffer, uint32_t buffer_size)
{
    const WearLevelingStateHeader_t* header = (const WearLevelingStateHeader_t*)buffer;
    uint32_t total_blocks = g_wear_leveling_configs[device_id].total_blocks;
    uint32_t erase_data_size = total_blocks * sizeof(uint32_t);
    uint32_t bad_block_bitmap_size = (total_blocks + 7) / 8;
    uint32_t expected_size = sizeof(WearLevelingStateHeader_t) + erase_data_size + bad_block_bitmap_size;

    if (buffer_size < expected_size ||
        header->total_blocks != total_blocks ||
        header->erase_data_size != erase_data_size) {
        return false;
    }

    // 解包擦除计数数据
    const uint32_t* erase_counts = (const uint32_t*)(buffer + sizeof(WearLevelingStateHeader_t));
    const uint8_t* bad_block_bitmap = (const uint8_t*)(buffer + sizeof(WearLevelingStateHeader_t) + erase_data_size);

    for (uint32_t i = 0; i < total_blocks; i++) {
        g_wear_leveling_blocks[device_id][i].erase_count = erase_counts[i];
        g_wear_leveling_blocks[device_id][i].is_bad = (bad_block_bitmap[i / 8] & (1 << (i % 8))) != 0;
        g_wear_leveling_blocks[device_id][i].last_access = 0; // 重置访问时间
    }

    return true;
}
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

#endif /* ENABLE_WEAR_LEVELING */