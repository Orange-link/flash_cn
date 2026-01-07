/**
 * @file flash_exapi.c
 * @brief 多设备Flash操作管理实现
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2025-12-29
 *
 * @details 该文件实现了多设备Flash操作的管理功能，
 *          包括设备注册、注销和操作分发。
 *
 * 修改历史:
 * - 2025-12-29 王洲洋 初版创建
 */

#include "flash_exapi.h"
#include <string.h>

/* ============================================================================
 * 全局变量定义
 * ============================================================================ */

/**
 * @brief 静态设备操作集数组
 */
static FlashEx_Operations_t g_device_operations[PARAMETER_NVRAM_COUNT];

/**
 * @brief 设备注册状态标记数组
 */
static bool g_device_registered[PARAMETER_NVRAM_COUNT] = { 0 };

/**
 * @brief 已注册设备数量
 */
static uint32_t g_registered_count = 0;

/* ============================================================================
 * 多设备管理函数实现
 * ============================================================================ */

/**
 * @brief 注册设备操作集到设备表
 * @param[in] ops 要注册的操作集指针
 * @return FLASH_Status 注册结果
 */
FLASH_Status FlashEx_RegisterDevice(const FlashEx_Operations_t* ops)
{
    if (ops == NULL) {
        return FLASH_ERROR_INVALID_PARAM;
    }

    // 检查设备ID有效性
    if (ops->ID >= PARAMETER_NVRAM_COUNT) {
        return FLASH_ERROR_INVALID_PARAM;
    }

    // 检查设备是否已注册
    if (g_device_registered[ops->ID]) {
        return FLASH_ERROR_DEVICE_ALREADY_REGISTERED;
    }

    // 检查必需函数
    if (ops->Erase == NULL || ops->Write == NULL ||
        ops->Read == NULL || ops->GetTick == NULL) {
        return FLASH_ERROR_INVALID_PARAM;
    }

    // 检查设备表是否已满
    if (g_registered_count >= PARAMETER_NVRAM_COUNT) {
        return FLASH_ERROR_DEVICE_TABLE_FULL;
    }

    // 复制操作集到设备表
    memcpy(&g_device_operations[ops->ID], ops, sizeof(FlashEx_Operations_t));
    g_device_registered[ops->ID] = true;
    g_registered_count++;

    return FLASH_COMPLETE;
}

/**
 * @brief 根据设备ID注销设备操作集
 * @param[in] id 设备ID
 * @return FLASH_Status 注销结果
 */
FLASH_Status FlashEx_UnregisterDevice(uint8_t id)
{
    if (id >= PARAMETER_NVRAM_COUNT) {
        return FLASH_ERROR_INVALID_PARAM;
    }

    if (!g_device_registered[id]) {
        return FLASH_ERROR_DEVICE_NOT_FOUND;
    }

    // 调用设备的反初始化函数
    if (g_device_operations[id].Deinit != NULL) {
        g_device_operations[id].Deinit(g_device_operations[id].user_data);
    }

    // 清除设备注册状态
    memset(&g_device_operations[id], 0, sizeof(FlashEx_Operations_t));
    g_device_registered[id] = false;
    g_registered_count--;

    return FLASH_COMPLETE;
}

/**
 * @brief 根据设备ID获取操作集
 * @param[in] id 设备ID
 * @return const FlashEx_Operations_t* 操作集指针，NULL表示未找到
 */
const FlashEx_Operations_t* FlashEx_GetDeviceOperations(uint8_t id)
{
    if (id >= PARAMETER_NVRAM_COUNT || !g_device_registered[id]) {
        return NULL;
    }
    return &g_device_operations[id];
}

/**
 * @brief 获取已注册的设备数量
 * @return uint32_t 已注册设备数量
 */
uint32_t FlashEx_GetRegisteredDeviceCount(void)
{
    return g_registered_count;
}

/**
 * @brief 检查设备是否已注册
 * @param[in] id 设备ID
 * @return bool true-已注册，false-未注册
 */
bool FlashEx_IsDeviceRegistered(uint8_t id)
{
    if (id >= PARAMETER_NVRAM_COUNT) {
        return false;
    }
    return g_device_registered[id];
}

/**
 * @brief 获取所有已注册设备的ID列表
 * @param[out] id_list 输出参数，存储设备ID的数组
 * @param[in] max_count 数组最大容量
 * @return uint32_t 实际填充的设备数量
 */
uint32_t FlashEx_GetRegisteredDeviceList(uint8_t* id_list, uint32_t max_count)
{
    if (id_list == NULL || max_count == 0) {
        return 0;
    }

    uint32_t count = 0;
    for (uint8_t i = 0; i < PARAMETER_NVRAM_COUNT && count < max_count; i++) {
        if (g_device_registered[i]) {
            id_list[count++] = i;
        }
    }

    return count;
}

/* ============================================================================
 * 设备操作接口实现
 * ============================================================================ */

/**
 * @brief 对指定设备执行擦除操作
 * @param[in] id 目标设备ID
 * @param[in] addr 起始地址
 * @param[in] size 擦除大小
 * @return FLASH_Status 操作结果
 */
FLASH_Status FlashEx_EraseDevice(uint8_t id, uint32_t addr, uint32_t size)
{
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(id);
    if (ops == NULL) {
        return FLASH_ERROR_DEVICE_NOT_FOUND;
    }

    return ops->Erase(addr, size, ops->user_data);
}

/**
 * @brief 对指定设备执行写入操作
 * @param[in] id 目标设备ID
 * @param[in] addr 目标地址
 * @param[in] data 数据指针
 * @param[in] size 数据大小
 * @return FLASH_Status 操作结果
 */
FLASH_Status FlashEx_WriteDevice(uint8_t id, uint32_t addr, const void* data, uint32_t size)
{
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(id);
    if (ops == NULL) {
        return FLASH_ERROR_DEVICE_NOT_FOUND;
    }

    return ops->Write(addr, data, size, ops->user_data);
}

/**
 * @brief 对指定设备执行读取操作
 * @param[in] id 目标设备ID
 * @param[in] addr 源地址
 * @param[out] buffer 目标缓冲区
 * @param[in] size 读取大小
 * @return FLASH_Status 操作结果
 */
FLASH_Status FlashEx_ReadDevice(uint8_t id, uint32_t addr, void* buffer, uint32_t size)
{
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(id);
    if (ops == NULL) {
        return FLASH_ERROR_DEVICE_NOT_FOUND;
    }

    return ops->Read(addr, buffer, size, ops->user_data);
}

/**
 * @brief 初始化指定设备
 * @param[in] id 设备ID
 * @return FLASH_Status 初始化结果
 */
FLASH_Status FlashEx_InitDevice(uint8_t id)
{
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(id);
    if (ops == NULL) {
        return FLASH_ERROR_DEVICE_NOT_FOUND;
    }

    if (ops->Init != NULL) {
        return ops->Init(ops->user_data);
    }

    return FLASH_COMPLETE;
}

/**
 * @brief 反初始化指定设备
 * @param[in] id 设备ID
 * @return FLASH_Status 反初始化结果
 */
FLASH_Status FlashEx_DeinitDevice(uint8_t id)
{
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(id);
    if (ops == NULL) {
        return FLASH_ERROR_DEVICE_NOT_FOUND;
    }

    if (ops->Deinit != NULL) {
        ops->Deinit(ops->user_data);
    }

    return FLASH_COMPLETE;
}

