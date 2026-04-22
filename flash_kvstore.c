/**
 * @file flash_kvstore.c
 * @brief Flash 键值存储模块实现
 * @author 王洲洋
 * @email Wzy503127902@163.com
 * @version V1.0
 * @date 2026-04-22
 *
 * @details 基于哈希表的键值存储模块实现，对指定存储块进行 key-value 管理。
 *          手动模式只提供哈希索引与地址查询；自动模式内部调用 FlashEx 完成读写。
 *
 * 修改历史:
 * - 2026-04-22 王洲洋 初版创建
 */

#include "flash_kvstore.h"

#ifdef ENABLE_KVSTORE

#include "flash_exapi.h"
#include "flash_partition.h"
#include <string.h>
#include <stdlib.h>

/* ============================================================================
 * 全局变量定义
 * ============================================================================ */

/**
 * @brief KVStore 实例数组，每个实例对应一个独立的存储块管理方案
 */
static KVStoreInstance_t g_kvstore_instances[KVSTORE_MAX_COUNT];

/* ============================================================================
 * 内部辅助函数声明
 * ============================================================================ */

/**
 * @brief 计算字符串 key 的哈希值（映射到桶索引）
 */
static uint32_t kvstore_hash(const char* key);

/**
 * @brief 在 RAM 哈希表中查找节点
 * @return 找到返回节点指针，否则返回 NULL
 */
static KVStoreBucketNode_t* kvstore_find_node(KVStoreInstance_t* inst, const char* key);

/**
 * @brief 在 RAM 哈希表中插入或更新节点
 */
static KVStoreStatus_t kvstore_insert_node(KVStoreInstance_t* inst, const char* key,
                                            uint32_t block_offset, uint32_t value_size);

/**
 * @brief 从 RAM 哈希表中移除节点并释放内存
 */
static KVStoreStatus_t kvstore_remove_node(KVStoreInstance_t* inst, const char* key);

/**
 * @brief 清空 RAM 哈希表（释放所有节点内存）
 */
static void kvstore_clear_index(KVStoreInstance_t* inst);

#if KVSTORE_MODE >= KVSTORE_MODE_AUTO
/**
 * @brief 扫描存储块，将有效条目头加载到 RAM 哈希索引
 */
static KVStoreStatus_t kvstore_scan_block(KVStoreInstance_t* inst);

/**
 * @brief 将条目头写入 Flash
 */
static KVStoreStatus_t kvstore_write_entry_header(KVStoreInstance_t* inst,
                                                   uint32_t offset,
                                                   const KVStoreEntry_t* entry);
/**
 * @brief 将条目头魔术数置为无效（软删除）
 */
static KVStoreStatus_t kvstore_invalidate_entry(KVStoreInstance_t* inst, uint32_t offset);
#endif /* KVSTORE_MODE >= KVSTORE_MODE_AUTO */

/* ============================================================================
 * 内部辅助函数实现
 * ============================================================================ */

/**
 * @brief DJB2 哈希算法，将 key 映射到桶索引
 */
static uint32_t kvstore_hash(const char* key)
{
    uint32_t hash = 5381;
    while (*key) {
        // hash = hash * 33 + c
        hash = ((hash << 5) + hash) + (uint8_t)(*key);
        key++;
    }
    return hash % KVSTORE_BUCKET_COUNT;
}

/**
 * @brief 在 RAM 哈希表中查找 key 对应的节点
 */
static KVStoreBucketNode_t* kvstore_find_node(KVStoreInstance_t* inst, const char* key)
{
    uint32_t bucket = kvstore_hash(key);
    KVStoreBucketNode_t* node = inst->buckets[bucket];

    // 遍历链表寻找匹配的 key
    while (node != NULL) {
        if (strncmp(node->key, key, KVSTORE_KEY_MAX_LEN - 1) == 0) {
            return node;
        }
        node = node->next;
    }
    return NULL;
}

/**
 * @brief 在 RAM 哈希表中插入新节点或更新已有节点的偏移与大小
 */
static KVStoreStatus_t kvstore_insert_node(KVStoreInstance_t* inst, const char* key,
                                            uint32_t block_offset, uint32_t value_size)
{
    // 先检查是否已存在，存在则更新
    KVStoreBucketNode_t* existing = kvstore_find_node(inst, key);
    if (existing != NULL) {
        existing->block_offset = block_offset;
        existing->value_size   = value_size;
        return KVSTORE_SUCCESS;
    }

    // 不存在则分配新节点并头插到对应桶链表
    KVStoreBucketNode_t* node = (KVStoreBucketNode_t*)malloc(sizeof(KVStoreBucketNode_t));
    if (node == NULL) {
        return KVSTORE_ERROR_NO_SPACE;
    }

    strncpy(node->key, key, KVSTORE_KEY_MAX_LEN - 1);
    node->key[KVSTORE_KEY_MAX_LEN - 1] = '\0';
    node->block_offset = block_offset;
    node->value_size   = value_size;

    uint32_t bucket = kvstore_hash(key);
    node->next             = inst->buckets[bucket];
    inst->buckets[bucket]  = node;
    inst->entry_count++;

    return KVSTORE_SUCCESS;
}

/**
 * @brief 从 RAM 哈希表中移除指定 key 的节点并释放内存
 */
static KVStoreStatus_t kvstore_remove_node(KVStoreInstance_t* inst, const char* key)
{
    uint32_t bucket           = kvstore_hash(key);
    KVStoreBucketNode_t* prev = NULL;
    KVStoreBucketNode_t* curr = inst->buckets[bucket];

    // 遍历桶链表找到目标节点
    while (curr != NULL) {
        if (strncmp(curr->key, key, KVSTORE_KEY_MAX_LEN - 1) == 0) {
            // 摘链
            if (prev == NULL) {
                inst->buckets[bucket] = curr->next;
            } else {
                prev->next = curr->next;
            }
            free(curr);
            inst->entry_count--;
            return KVSTORE_SUCCESS;
        }
        prev = curr;
        curr = curr->next;
    }
    return KVSTORE_ERROR_KEY_NOT_FOUND;
}

/**
 * @brief 释放哈希表中所有桶链表节点的内存
 */
static void kvstore_clear_index(KVStoreInstance_t* inst)
{
    for (uint32_t i = 0; i < KVSTORE_BUCKET_COUNT; i++) {
        KVStoreBucketNode_t* node = inst->buckets[i];
        while (node != NULL) {
            KVStoreBucketNode_t* next = node->next;
            free(node);
            node = next;
        }
        inst->buckets[i] = NULL;
    }
    inst->entry_count  = 0;
    inst->used_offset  = 0;
}

#if KVSTORE_MODE >= KVSTORE_MODE_AUTO
/**
 * @brief 扫描存储块，将有效条目加载到 RAM 哈希索引
 *
 * @details 从块头依次读取 KVStoreEntry_t，识别魔术数有效的条目并插入索引，
 *          直到遇到全 0xFF（空白区域）或超出块大小为止。
 */
static KVStoreStatus_t kvstore_scan_block(KVStoreInstance_t* inst)
{
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(inst->config.device_id);
    if (ops == NULL || ops->Read == NULL) {
        return KVSTORE_ERROR_READ_FAILED;
    }

    uint32_t offset = 0;
    KVStoreEntry_t entry;

    while (offset + sizeof(KVStoreEntry_t) <= inst->config.block_size) {
        // 读取一个条目头
        FLASH_Status st = ops->Read(
            inst->config.block_start_addr + offset,
            &entry, sizeof(KVStoreEntry_t), ops->user_data);

        if (st != FLASH_COMPLETE) {
            return KVSTORE_ERROR_READ_FAILED;
        }

        // 遇到空白区域，扫描结束
        if (entry.magic == 0xFFFFFFFFU) {
            inst->used_offset = offset;
            break;
        }

        // 魔术数有效则加入索引，无效（已删除）则跳过
        if (entry.magic == KVSTORE_ENTRY_MAGIC) {
            kvstore_insert_node(inst, entry.key, entry.block_offset, entry.value_size);
        }

        // 推进到下一条目头（条目头固定大小，value 紧随其后）
        offset += sizeof(KVStoreEntry_t) + entry.value_size;
    }

    return KVSTORE_SUCCESS;
}

/**
 * @brief 将条目头写入 Flash 指定偏移处
 */
static KVStoreStatus_t kvstore_write_entry_header(KVStoreInstance_t* inst,
                                                   uint32_t offset,
                                                   const KVStoreEntry_t* entry)
{
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(inst->config.device_id);
    if (ops == NULL || ops->Write == NULL) {
        return KVSTORE_ERROR_WRITE_FAILED;
    }

    FLASH_Status st = ops->Write(
        inst->config.block_start_addr + offset,
        entry, sizeof(KVStoreEntry_t), ops->user_data);

    return (st == FLASH_COMPLETE) ? KVSTORE_SUCCESS : KVSTORE_ERROR_WRITE_FAILED;
}

/**
 * @brief 将指定偏移处的条目头魔术数软删除（写为 0x00000000）
 */
static KVStoreStatus_t kvstore_invalidate_entry(KVStoreInstance_t* inst, uint32_t offset)
{
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(inst->config.device_id);
    if (ops == NULL || ops->Write == NULL) {
        return KVSTORE_ERROR_WRITE_FAILED;
    }

    // 只覆写魔术数字段（4字节），将其清零表示无效
    uint32_t invalid_magic = 0x00000000U;
    FLASH_Status st = ops->Write(
        inst->config.block_start_addr + offset,
        &invalid_magic, sizeof(uint32_t), ops->user_data);

    return (st == FLASH_COMPLETE) ? KVSTORE_SUCCESS : KVSTORE_ERROR_WRITE_FAILED;
}
#endif /* KVSTORE_MODE >= KVSTORE_MODE_AUTO */

/* ============================================================================
 * 公共 API 实现
 * ============================================================================ */

/**
 * @brief 初始化一个 KVStore 实例
 */
KVStoreStatus_t KVStore_Init(const KVStoreConfig_t* config)
{
    // 参数合法性校验
    if (config == NULL) {
        return KVSTORE_ERROR_INVALID_PARAM;
    }
    if (config->ID >= KVSTORE_MAX_COUNT) {
        return KVSTORE_ERROR_INVALID_PARAM;
    }
    if (config->block_size == 0) {
        return KVSTORE_ERROR_INVALID_PARAM;
    }

    KVStoreInstance_t* inst = &g_kvstore_instances[config->ID];

    // 若已初始化，先清理旧状态
    if (inst->is_initialized) {
        KVStore_Deinit(config->ID);
    }

    // 初始化实例
    memset(inst, 0, sizeof(KVStoreInstance_t));
    inst->config = *config;

#if KVSTORE_MODE >= KVSTORE_MODE_AUTO
    // 自动模式：扫描存储块，恢复已有键值索引
    KVStoreStatus_t scan_res = kvstore_scan_block(inst);
    if (scan_res != KVSTORE_SUCCESS) {
        // 扫描失败不影响初始化，索引为空（相当于空块）
        inst->used_offset = 0;
    }
#endif

    inst->is_initialized = true;
    return KVSTORE_SUCCESS;
}

/**
 * @brief 反初始化一个 KVStore 实例
 */
KVStoreStatus_t KVStore_Deinit(uint8_t id)
{
    if (id >= KVSTORE_MAX_COUNT) {
        return KVSTORE_ERROR_INVALID_PARAM;
    }

    KVStoreInstance_t* inst = &g_kvstore_instances[id];
    if (!inst->is_initialized) {
        return KVSTORE_ERROR_NOT_INITIALIZED;
    }

    // 释放 RAM 哈希索引内存
    kvstore_clear_index(inst);
    inst->is_initialized = false;
    return KVSTORE_SUCCESS;
}

/**
 * @brief 格式化存储块
 */
KVStoreStatus_t KVStore_Format(uint8_t id)
{
    if (id >= KVSTORE_MAX_COUNT) {
        return KVSTORE_ERROR_INVALID_PARAM;
    }

    KVStoreInstance_t* inst = &g_kvstore_instances[id];
    if (!inst->is_initialized) {
        return KVSTORE_ERROR_NOT_INITIALIZED;
    }

#if KVSTORE_MODE >= KVSTORE_MODE_AUTO
    // 自动模式：擦除存储块
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(inst->config.device_id);
    if (ops == NULL || ops->Erase == NULL) {
        return KVSTORE_ERROR_WRITE_FAILED;
    }
    FLASH_Status st = ops->Erase(
        inst->config.block_start_addr, inst->config.block_size, ops->user_data);
    if (st != FLASH_COMPLETE) {
        return KVSTORE_ERROR_WRITE_FAILED;
    }
#endif

    // 清空 RAM 索引
    kvstore_clear_index(inst);
    return KVSTORE_SUCCESS;
}

/**
 * @brief 查询指定 key 是否存在
 */
bool KVStore_Exists(uint8_t id, const char* key)
{
    if (id >= KVSTORE_MAX_COUNT || key == NULL) {
        return false;
    }
    if (!g_kvstore_instances[id].is_initialized) {
        return false;
    }
    return kvstore_find_node(&g_kvstore_instances[id], key) != NULL;
}

/**
 * @brief 根据 key 查询 value 的绝对地址和大小（手动/自动模式均可用）
 */
KVStoreStatus_t KVStore_GetAddr(uint8_t id, const char* key,
                                uint32_t* out_addr, uint32_t* out_size)
{
    if (id >= KVSTORE_MAX_COUNT || key == NULL ||
        out_addr == NULL || out_size == NULL) {
        return KVSTORE_ERROR_INVALID_PARAM;
    }

    KVStoreInstance_t* inst = &g_kvstore_instances[id];
    if (!inst->is_initialized) {
        return KVSTORE_ERROR_NOT_INITIALIZED;
    }

    // 在 RAM 哈希索引中查找
    KVStoreBucketNode_t* node = kvstore_find_node(inst, key);
    if (node == NULL) {
        return KVSTORE_ERROR_KEY_NOT_FOUND;
    }

    // 返回 value 的绝对地址（起始地址 + 块内偏移）
    *out_addr = inst->config.block_start_addr + node->block_offset;
    *out_size = node->value_size;
    return KVSTORE_SUCCESS;
}

#if KVSTORE_MODE >= KVSTORE_MODE_AUTO
/* ============================================================================
 * 自动模式 API 实现
 * ============================================================================ */

/**
 * @brief 写入或更新一个键值对
 */
KVStoreStatus_t KVStore_Set(uint8_t id, const char* key,
                            const void* value, uint32_t value_size)
{
    if (id >= KVSTORE_MAX_COUNT || key == NULL || value == NULL || value_size == 0) {
        return KVSTORE_ERROR_INVALID_PARAM;
    }
    if (value_size > KVSTORE_VALUE_MAX_SIZE) {
        return KVSTORE_ERROR_VALUE_TOO_LARGE;
    }

    KVStoreInstance_t* inst = &g_kvstore_instances[id];
    if (!inst->is_initialized) {
        return KVSTORE_ERROR_NOT_INITIALIZED;
    }

    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(inst->config.device_id);
    if (ops == NULL || ops->Write == NULL) {
        return KVSTORE_ERROR_WRITE_FAILED;
    }

    // 检查是否有足够空间追加新条目
    uint32_t needed = sizeof(KVStoreEntry_t) + value_size;
    if (inst->used_offset + needed > inst->config.block_size) {
        return KVSTORE_ERROR_NO_SPACE;
    }

    // 若 key 已存在，软删除旧条目头（value 空间暂不回收，等 GC）
    KVStoreBucketNode_t* old = kvstore_find_node(inst, key);
    if (old != NULL) {
        // 旧条目头偏移 = old->block_offset - sizeof(KVStoreEntry_t)
        uint32_t old_header_offset = old->block_offset - sizeof(KVStoreEntry_t);
        kvstore_invalidate_entry(inst, old_header_offset);
    }

    // 计算新条目的写入偏移：条目头在 used_offset，value 紧随其后
    uint32_t header_offset = inst->used_offset;
    uint32_t value_offset  = header_offset + sizeof(KVStoreEntry_t);

    // 填写条目头并写入 Flash
    KVStoreEntry_t entry;
    entry.magic       = KVSTORE_ENTRY_MAGIC;
    entry.value_size  = value_size;
    entry.block_offset = value_offset;
    entry.crc         = 0;  /* 预留，暂不计算 */
    strncpy(entry.key, key, KVSTORE_KEY_MAX_LEN - 1);
    entry.key[KVSTORE_KEY_MAX_LEN - 1] = '\0';

    KVStoreStatus_t st = kvstore_write_entry_header(inst, header_offset, &entry);
    if (st != KVSTORE_SUCCESS) {
        return st;
    }

    // 写入 value 数据
    FLASH_Status fst = ops->Write(
        inst->config.block_start_addr + value_offset,
        value, value_size, ops->user_data);
    if (fst != FLASH_COMPLETE) {
        return KVSTORE_ERROR_WRITE_FAILED;
    }

    // 更新 RAM 索引和游标
    kvstore_insert_node(inst, key, value_offset, value_size);
    inst->used_offset += needed;

    return KVSTORE_SUCCESS;
}

/**
 * @brief 读取指定 key 的 value
 */
KVStoreStatus_t KVStore_Get(uint8_t id, const char* key,
                            void* buffer, uint32_t buffer_size,
                            uint32_t* out_size)
{
    if (id >= KVSTORE_MAX_COUNT || key == NULL ||
        buffer == NULL || buffer_size == 0) {
        return KVSTORE_ERROR_INVALID_PARAM;
    }

    KVStoreInstance_t* inst = &g_kvstore_instances[id];
    if (!inst->is_initialized) {
        return KVSTORE_ERROR_NOT_INITIALIZED;
    }

    // 从 RAM 索引获取 value 位置
    KVStoreBucketNode_t* node = kvstore_find_node(inst, key);
    if (node == NULL) {
        return KVSTORE_ERROR_KEY_NOT_FOUND;
    }

    // buffer 必须足够容纳 value
    if (buffer_size < node->value_size) {
        return KVSTORE_ERROR_VALUE_TOO_LARGE;
    }

    // 从 Flash 读取 value
    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(inst->config.device_id);
    if (ops == NULL || ops->Read == NULL) {
        return KVSTORE_ERROR_READ_FAILED;
    }

    FLASH_Status fst = ops->Read(
        inst->config.block_start_addr + node->block_offset,
        buffer, node->value_size, ops->user_data);

    if (fst != FLASH_COMPLETE) {
        return KVSTORE_ERROR_READ_FAILED;
    }

    if (out_size != NULL) {
        *out_size = node->value_size;
    }
    return KVSTORE_SUCCESS;
}

/**
 * @brief 删除指定 key
 */
KVStoreStatus_t KVStore_Delete(uint8_t id, const char* key)
{
    if (id >= KVSTORE_MAX_COUNT || key == NULL) {
        return KVSTORE_ERROR_INVALID_PARAM;
    }

    KVStoreInstance_t* inst = &g_kvstore_instances[id];
    if (!inst->is_initialized) {
        return KVSTORE_ERROR_NOT_INITIALIZED;
    }

    KVStoreBucketNode_t* node = kvstore_find_node(inst, key);
    if (node == NULL) {
        return KVSTORE_ERROR_KEY_NOT_FOUND;
    }

    // 软删除：将 Flash 中条目头魔术数置为无效
    uint32_t header_offset = node->block_offset - sizeof(KVStoreEntry_t);
    KVStoreStatus_t st = kvstore_invalidate_entry(inst, header_offset);
    if (st != KVSTORE_SUCCESS) {
        return st;
    }

    // 从 RAM 索引中移除
    kvstore_remove_node(inst, key);
    return KVSTORE_SUCCESS;
}

/**
 * @brief 碎片整理（GC）：将所有有效键值数据紧凑重写到块头部
 */
KVStoreStatus_t KVStore_GC(uint8_t id)
{
    if (id >= KVSTORE_MAX_COUNT) {
        return KVSTORE_ERROR_INVALID_PARAM;
    }

    KVStoreInstance_t* inst = &g_kvstore_instances[id];
    if (!inst->is_initialized) {
        return KVSTORE_ERROR_NOT_INITIALIZED;
    }

    const FlashEx_Operations_t* ops = FlashEx_GetDeviceOperations(inst->config.device_id);
    if (ops == NULL || ops->Read == NULL || ops->Write == NULL || ops->Erase == NULL) {
        return KVSTORE_ERROR_WRITE_FAILED;
    }

    // 申请临时缓冲区，将所有有效数据暂存于 RAM
    uint8_t* tmp = (uint8_t*)malloc(inst->config.block_size);
    if (tmp == NULL) {
        return KVSTORE_ERROR_NO_SPACE;
    }
    memset(tmp, 0xFF, inst->config.block_size);

    // 遍历 RAM 哈希索引，将每个有效 key-value 按新格式紧密打包到临时缓冲区
    uint32_t write_cursor = 0;
    for (uint32_t b = 0; b < KVSTORE_BUCKET_COUNT; b++) {
        KVStoreBucketNode_t* node = inst->buckets[b];
        while (node != NULL) {
            uint32_t needed = sizeof(KVStoreEntry_t) + node->value_size;
            if (write_cursor + needed > inst->config.block_size) {
                // 理论上不应触发（GC 只是整理，不会增加总量）
                free(tmp);
                return KVSTORE_ERROR_NO_SPACE;
            }

            // 构造新条目头写入临时缓冲区
            KVStoreEntry_t entry;
            entry.magic        = KVSTORE_ENTRY_MAGIC;
            entry.value_size   = node->value_size;
            entry.block_offset = write_cursor + sizeof(KVStoreEntry_t);
            entry.crc          = 0;
            strncpy(entry.key, node->key, KVSTORE_KEY_MAX_LEN - 1);
            entry.key[KVSTORE_KEY_MAX_LEN - 1] = '\0';
            memcpy(tmp + write_cursor, &entry, sizeof(KVStoreEntry_t));

            // 从 Flash 读出旧 value，写入临时缓冲区
            ops->Read(inst->config.block_start_addr + node->block_offset,
                      tmp + write_cursor + sizeof(KVStoreEntry_t),
                      node->value_size, ops->user_data);

            write_cursor += needed;
            node = node->next;
        }
    }

    // 擦除存储块
    FLASH_Status fst = ops->Erase(
        inst->config.block_start_addr, inst->config.block_size, ops->user_data);
    if (fst != FLASH_COMPLETE) {
        free(tmp);
        return KVSTORE_ERROR_WRITE_FAILED;
    }

    // 将整理后的数据写回 Flash
    fst = ops->Write(inst->config.block_start_addr, tmp, write_cursor, ops->user_data);
    free(tmp);
    if (fst != FLASH_COMPLETE) {
        return KVSTORE_ERROR_WRITE_FAILED;
    }

    // 清空旧 RAM 索引，重新扫描刷新偏移
    kvstore_clear_index(inst);
    kvstore_scan_block(inst);

    return KVSTORE_SUCCESS;
}

#endif /* KVSTORE_MODE >= KVSTORE_MODE_AUTO */

#endif /* ENABLE_KVSTORE */
