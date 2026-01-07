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
 */

#ifdef ENABLE_WEAR_LEVELING

#include "flash_wear_leveling.h"
#include "flash_exapi.h"
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * 全局变量定义
 * ============================================================================ */

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
/**
 * @brief 磨损均衡块信息数组
 */
static WearLevelingBlockInfo_t* g_wear_leveling_blocks[PARAMETER_NVRAM_COUNT] = {NULL};
#endif

/**
 * @brief 磨损均衡配置数组
 */
static WearLevelingConfig_t g_wear_leveling_configs[PARAMETER_NVRAM_COUNT];

/**
 * @brief 磨损均衡初始化状态数组
 */
static bool g_wear_leveling_initialized[PARAMETER_NVRAM_COUNT] = {false};

#if WEAR_LEVELING_LEVEL == WEAR_LEVELING_LEVEL_LIGHT
/**
 * @brief 当前块索引数组（轻量化模式）
 */
static uint32_t g_current_block_index[PARAMETER_NVRAM_COUNT] = {0};
#endif

/**
 * @brief 磨损均衡状态存储结构体
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
typedef struct {
    uint32_t magic;                      /**< 魔术数 */
    uint32_t version;                    /**< 版本号 */
    uint32_t total_blocks;               /**< 总块数 */
    uint32_t bad_block_count;            /**< 坏块数量 */
    uint32_t erase_data_size;            /**< 擦除数据大小 */
    // 后面跟着擦除计数数据和坏块位图
} WearLevelingStateHeader_t;

#define WEAR_LEVELING_STATE_MAGIC     0x574C5354U  /**< "WLST" */
#define WEAR_LEVELING_STATE_VERSION   0x00010000U
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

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

/**
 * @brief 计算块索引对应的地址
 * @param device_id 设备ID
 * @param block_index 块索引
 * @return uint32_t 块起始地址
 */
static uint32_t WearLeveling_GetBlockAddress(uint8_t device_id, uint32_t block_index);

/**
 * @brief 找到擦除计数最少的块
 * @param device_id 设备ID
 * @param required_blocks 需要的块数
 * @return uint32_t 选中的块索引，失败返回UINT32_MAX
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
static uint32_t WearLeveling_FindLeastWornBlock(uint8_t device_id, uint32_t required_blocks);
#endif

/**
 * @brief 计算保存状态所需的空间大小
 * @param device_id 设备ID
 * @return uint32_t 所需空间大小（字节）
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
static uint32_t WearLeveling_CalculateStateSize(uint8_t device_id);
#endif

/**
 * @brief 打包状态数据到缓冲区
 * @param device_id 设备ID
 * @param buffer 输出缓冲区
 * @param buffer_size 缓冲区大小
 * @return bool true-成功，false-失败
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
static bool WearLeveling_PackState(uint8_t device_id, uint8_t* buffer, uint32_t buffer_size);
#endif

/**
 * @brief 从缓冲区解包状态数据
 * @param device_id 设备ID
 * @param buffer 输入缓冲区
 * @param buffer_size 缓冲区大小
 * @return bool true-成功，false-失败
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
static bool WearLeveling_UnpackState(uint8_t device_id, const uint8_t* buffer, uint32_t buffer_size);
#endif

/*********************************************************************
 * 函数实现
 **********************************************************************/

/**
 * @brief 初始化磨损均衡模块
 */
WearLevelingStatus_t WearLeveling_Init(uint8_t device_id, const WearLevelingConfig_t* config)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (config == NULL) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!WearLeveling_ValidateConfig(device_id, config)) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (g_wear_leveling_initialized[device_id]) {
        WearLeveling_Deinit(device_id);
    }

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
    // 分配内存存储块信息
    g_wear_leveling_blocks[device_id] = (WearLevelingBlockInfo_t*)malloc(
        config->total_blocks * sizeof(WearLevelingBlockInfo_t));
    if (g_wear_leveling_blocks[device_id] == NULL) {
        return WEAR_LEVELING_ERROR_OUT_OF_MEMORY;
    }

    // 初始化块信息
    memset(g_wear_leveling_blocks[device_id], 0, config->total_blocks * sizeof(WearLevelingBlockInfo_t));
#endif

    // 复制配置
    memcpy(&g_wear_leveling_configs[device_id], config, sizeof(WearLevelingConfig_t));

    g_wear_leveling_initialized[device_id] = true;
    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 反初始化磨损均衡模块
 */
WearLevelingStatus_t WearLeveling_Deinit(uint8_t device_id)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
    if (g_wear_leveling_blocks[device_id] != NULL) {
        free(g_wear_leveling_blocks[device_id]);
        g_wear_leveling_blocks[device_id] = NULL;
    }
#endif

    memset(&g_wear_leveling_configs[device_id], 0, sizeof(WearLevelingConfig_t));
    g_wear_leveling_initialized[device_id] = false;
    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 选择最适合写入的块
 */
WearLevelingStatus_t WearLeveling_SelectBlock(uint8_t device_id, uint32_t required_size, uint32_t* selected_block)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    if (required_size == 0 || selected_block == NULL) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    // 计算需要的块数
    uint32_t required_blocks = (required_size + g_wear_leveling_configs[device_id].block_size - 1) /
                              g_wear_leveling_configs[device_id].block_size;

    if (required_blocks > g_wear_leveling_configs[device_id].total_blocks) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
    *selected_block = WearLeveling_FindLeastWornBlock(device_id, required_blocks);
#else
    // 轻量化模式：简单的轮询分配
    *selected_block = g_current_block_index[device_id];
    g_current_block_index[device_id] = (g_current_block_index[device_id] + required_blocks) %
                                      g_wear_leveling_configs[device_id].total_blocks;
#endif

    if (*selected_block == 0xFFFFFFFFU) {
        return WEAR_LEVELING_ERROR_BLOCK_NOT_FOUND;
    }

    return WEAR_LEVELING_SUCCESS;
}

/**
 * @brief 更新块的擦除计数
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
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

    if (g_wear_leveling_blocks[device_id][block_index].erase_count >= WEAR_LEVELING_MAX_ERASE_COUNT) {
        return WEAR_LEVELING_ERROR_MAX_ERASE_EXCEEDED;
    }

    g_wear_leveling_blocks[device_id][block_index].erase_count++;
    g_wear_leveling_blocks[device_id][block_index].last_access = 0; // TODO: 获取当前时间戳

    return WEAR_LEVELING_SUCCESS;
}
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 获取块的擦除计数
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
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
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 标记块为坏块
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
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
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 检查块是否为坏块
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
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
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 获取磨损均衡统计信息
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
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
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 保存磨损均衡状态到flash
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
WearLevelingStatus_t WearLeveling_SaveState(uint8_t device_id, uint32_t storage_addr)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    uint32_t state_size = WearLeveling_CalculateStateSize(device_id);
    uint8_t* buffer = (uint8_t*)malloc(state_size);
    if (buffer == NULL) {
        return WEAR_LEVELING_ERROR_OUT_OF_MEMORY;
    }

    if (!WearLeveling_PackState(device_id, buffer, state_size)) {
        free(buffer);
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    FLASH_Status flash_status = FlashEx_WriteDevice(device_id, storage_addr, buffer, state_size);
    free(buffer);

    if (flash_status != FLASH_COMPLETE) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM; // 可以根据需要映射flash错误
    }

    return WEAR_LEVELING_SUCCESS;
}
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 从flash加载磨损均衡状态
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
WearLevelingStatus_t WearLeveling_LoadState(uint8_t device_id, uint32_t storage_addr)
{
    if (device_id >= PARAMETER_NVRAM_COUNT) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    if (!g_wear_leveling_initialized[device_id]) {
        return WEAR_LEVELING_ERROR_NOT_INITIALIZED;
    }

    // 读取状态头
    WearLevelingStateHeader_t header;
    FLASH_Status flash_status = FlashEx_ReadDevice(device_id, storage_addr, (uint8_t*)&header, sizeof(header));
    if (flash_status != FLASH_COMPLETE) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    // 验证魔术数和版本
    if (header.magic != WEAR_LEVELING_STATE_MAGIC ||
        header.version != WEAR_LEVELING_STATE_VERSION ||
        header.total_blocks != g_wear_leveling_configs[device_id].total_blocks) {
        return WEAR_LEVELING_ERROR_INVALID_PARAM;
    }

    uint32_t state_size = WearLeveling_CalculateStateSize(device_id);
    uint8_t* buffer = (uint8_t*)malloc(state_size);
    if (buffer == NULL) {
        return WEAR_LEVELING_ERROR_OUT_OF_MEMORY;
    }

    flash_status = FlashEx_ReadDevice(device_id, storage_addr, buffer, state_size);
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
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/*********************************************************************
 * 静态函数实现
 **********************************************************************/

/**
 * @brief 验证配置参数
 */
static bool WearLeveling_ValidateConfig(uint8_t device_id, const WearLevelingConfig_t* config)
{
    if (config->block_size == 0 ||
        config->total_blocks == 0 ||
        config->total_blocks > WEAR_LEVELING_MAX_BLOCKS) {
        return false;
    }

    // 检查设备是否已注册
    if (!FlashEx_IsDeviceRegistered(device_id)) {
        return false;
    }

    return true;
}

/**
 * @brief 计算块索引对应的地址
 */
static uint32_t WearLeveling_GetBlockAddress(uint8_t device_id, uint32_t block_index)
{
    return g_wear_leveling_configs[device_id].start_address + block_index * g_wear_leveling_configs[device_id].block_size;
}

/**
 * @brief 找到擦除计数最少的块
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
static uint32_t WearLeveling_FindLeastWornBlock(uint8_t device_id, uint32_t required_blocks)
{
    uint32_t min_erase_count = 0xFFFFFFFFU;
    uint32_t selected_block = 0xFFFFFFFFU;

    // 简单算法：找到擦除计数最少的连续块
    // 这里简化处理，假设required_blocks=1
    for (uint32_t i = 0; i < g_wear_leveling_configs[device_id].total_blocks; i++) {
        if (!g_wear_leveling_blocks[device_id][i].is_bad &&
            g_wear_leveling_blocks[device_id][i].erase_count < min_erase_count) {
            min_erase_count = g_wear_leveling_blocks[device_id][i].erase_count;
            selected_block = i;
        }
    }

    return selected_block;
}
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 计算保存状态所需的空间大小
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
static uint32_t WearLeveling_CalculateStateSize(uint8_t device_id)
{
    uint32_t total_blocks = g_wear_leveling_configs[device_id].total_blocks;
    uint32_t erase_data_size = total_blocks * sizeof(uint32_t);  // 每个块的擦除计数
    uint32_t bad_block_bitmap_size = (total_blocks + 7) / 8;     // 坏块位图

    return sizeof(WearLevelingStateHeader_t) + erase_data_size + bad_block_bitmap_size;
}
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 打包状态数据到缓冲区
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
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
#endif /* WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL */

/**
 * @brief 从缓冲区解包状态数据
 */
#if WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL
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