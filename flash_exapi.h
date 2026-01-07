#pragma once
/**
* 文件名称: flashExApi.h
* 作者: 王洲洋
* 描述: 多设备Flash操作管理接口
*/

#ifndef FLASH_EXAPI_H
#define FLASH_EXAPI_H

#include <stdint.h>
#include <stdbool.h>

// 最大支持的存储设备数量
#ifndef PARAMETER_NVRAM_COUNT
#define PARAMETER_NVRAM_COUNT 8
#endif

/*********************************************************************
* 枚举和类型定义
**********************************************************************/
typedef enum {
	FLASH_COMPLETE = 0,
	FLASH_BUSY,
	FLASH_ERROR_PG,
	FLASH_ERROR_WRP,
	FLASH_ERROR_READ,
	FLASH_TIMEOUT,
	FLASH_ERROR_OPERATION,
	FLASH_ERROR_NOT_INITIALIZED,
	FLASH_ERROR_INVALID_PARAM,
	FLASH_ERROR_DEVICE_NOT_FOUND,    // 新增：设备未找到
	FLASH_ERROR_DEVICE_ALREADY_REGISTERED, // 新增：设备已注册
	FLASH_ERROR_DEVICE_TABLE_FULL    // 新增：设备表已满
} FLASH_Status;

// 函数指针类型定义保持不变
typedef FLASH_Status(*FlashEx_InitFunc_t)(void* user_data);
typedef void (*FlashEx_DeinitFunc_t)(void* user_data);
typedef FLASH_Status(*FlashEx_EraseFunc_t)(uint32_t addr, uint32_t size, void* user_data);
typedef FLASH_Status(*FlashEx_WriteFunc_t)(uint32_t addr, const void* data, uint32_t size, void* user_data);
typedef FLASH_Status(*FlashEx_ReadFunc_t)(uint32_t addr, void* buffer, uint32_t size, void* user_data);
typedef uint32_t(*FlashEx_GetTickFunc_t)(void);
typedef uint8_t(*FlashEx_CheckEmergencyFunc_t)(void* user_data);
typedef void (*FlashEx_LogOutputFunc_t)(uint8_t level, const char* message, void* user_data);

// 操作集结构体定义保持不变
typedef struct {
	uint8_t ID;
	FlashEx_InitFunc_t Init;
	FlashEx_DeinitFunc_t Deinit;
	FlashEx_EraseFunc_t Erase;
	FlashEx_WriteFunc_t Write;
	FlashEx_ReadFunc_t Read;
	FlashEx_GetTickFunc_t GetTick;
	FlashEx_CheckEmergencyFunc_t CheckEmergency;
	FlashEx_LogOutputFunc_t LogOutput;
	void* user_data;
} FlashEx_Operations_t;

/*********************************************************************
* 多设备管理接口
**********************************************************************/

/**
* @brief 注册设备操作集到设备表
* @param ops 要注册的操作集指针
* @return FLASH_Status 注册结果
*/
FLASH_Status FlashEx_RegisterDevice(const FlashEx_Operations_t* ops);

/**
* @brief 根据设备ID注销设备操作集
* @param id 设备ID
* @return FLASH_Status 注销结果
*/
FLASH_Status FlashEx_UnregisterDevice(uint8_t id);

/**
* @brief 根据设备ID获取操作集
* @param id 设备ID
* @return const FlashEx_Operations_t* 操作集指针，NULL表示未找到
*/
const FlashEx_Operations_t* FlashEx_GetDeviceOperations(uint8_t id);

/**
* @brief 获取已注册的设备数量
* @return uint32_t 已注册设备数量
*/
uint32_t FlashEx_GetRegisteredDeviceCount(void);

/**
* @brief 检查设备是否已注册
* @param id 设备ID
* @return bool true-已注册，false-未注册
*/
bool FlashEx_IsDeviceRegistered(uint8_t id);

/**
* @brief 获取所有已注册设备的ID列表
* @param id_list 输出参数，存储设备ID的数组
* @param max_count 数组最大容量
* @return uint32_t 实际填充的设备数量
*/
uint32_t FlashEx_GetRegisteredDeviceList(uint8_t* id_list, uint32_t max_count);

/*********************************************************************
* 设备操作接口（根据ID动态分发）
**********************************************************************/

/**
* @brief 对指定设备执行擦除操作
* @param id 目标设备ID
* @param addr 起始地址
* @param size 擦除大小
* @return FLASH_Status 操作结果
*/
FLASH_Status FlashEx_EraseDevice(uint8_t id, uint32_t addr, uint32_t size);

/**
* @brief 对指定设备执行写入操作
* @param id 目标设备ID
* @param addr 目标地址
* @param data 数据指针
* @param size 数据大小
* @return FLASH_Status 操作结果
*/
FLASH_Status FlashEx_WriteDevice(uint8_t id, uint32_t addr, const void* data, uint32_t size);

/**
* @brief 对指定设备执行读取操作
* @param id 目标设备ID
* @param addr 源地址
* @param buffer 目标缓冲区
* @param size 读取大小
* @return FLASH_Status 操作结果
*/
FLASH_Status FlashEx_ReadDevice(uint8_t id, uint32_t addr, void* buffer, uint32_t size);

/**
* @brief 初始化指定设备
* @param id 设备ID
* @return FLASH_Status 初始化结果
*/
FLASH_Status FlashEx_InitDevice(uint8_t id);

/**
* @brief 反初始化指定设备
* @param id 设备ID
* @return FLASH_Status 反初始化结果
*/
FLASH_Status FlashEx_DeinitDevice(uint8_t id);

#endif