# 前言
flash_cn 库是一个对于掉电数据的管理库，基于可裁剪化的设计，让用户可以通过配置文件根据自己的需求，在轻量化、安全性、稳定性以及功能性中权衡取舍，轻松配置出适应自己的掉电数据管理方案。本库的开发对象并非是某个型号或者类型的非易失存储器，而是嵌入式系统中基于非易失存储器的数据管理本身。

该文档对 flash_cn 的所有用户可用的外部接口均做了说明，但用户如果只想直接使用，可以直接查看文章最后的使用案例，案例中描述了基本的使用场景并提供了已经完成的配置文件和示例代码，用于实际项目中的快速开发。

flash_cn 的命名思路来自于 comprehensive 和 nano，指全面功能性的内存管理机制和全面可裁剪的轻量化设计，恰巧 cn 也是 china 的缩写，同时也不容易与用户自定义的相关命名重复，因此采用了 flash_cn 的命名。
# 一、可裁剪配置

**作用**

`flash_config.h` 是用户在使用 flash_cn 前必须关注的配置文件，通过对其中宏定义的管控，可以裁剪用户不需要的模块或者选择需要的应用场景。

**说明**

`flash_config.h` 是 flash_cn 实现功能配置的关键文件，如果没有该文件，flash_cn 会按照最轻量化的模式执行。

**通用配置项**

| 宏定义 | 说明 |
| :--- | :--- |
| `PARAMETER_NVRAM_COUNT` | 存储器数量，决定内部静态数组的大小 |
| `MAX_PARTITION_COUNT` | 单个存储器内最大分区数量 |
| `PARTITION_NAME_MAX_LEN` | 分区名称字符串最大长度 |
| `PARTITION_TABLE_MAGIC` | 分区表魔术数，用于识别有效分区表 |
| `PARTITION_TABLE_VERSION` | 分区表版本号，高字节为主版本，主版本相同即认为兼容 |

**功能模块裁剪**

| 宏定义 | 说明 |
| :--- | :--- |
| `CRC_LEVEL1` | 启用后对存储结构头进行 CRC16 CCITT 校验 |
| `CRC_LEVEL2` | 启用后对每个分区条目单独进行 CRC 校验（注释掉则关闭） |
| `ENABLE_WEAR_LEVELING` | 启用磨损均衡模块 |
| `WEAR_LEVELING_LEVEL` | 磨损均衡级别：`WEAR_LEVELING_LEVEL_LIGHT`（轮询）或 `WEAR_LEVELING_LEVEL_FULL`（全面管理） |
| `WEAR_LEVELING_COUNT` | 可配置的磨损均衡方案最大数量 |

**启动模式**

多个启动模式宏同时定义时，`BOOT_MODE_ARG` 优先级最高：

| 宏定义 | 说明 |
| :--- | :--- |
| `BOOT_MODE_ARG` | 由用户在代码中直接传入合法的分区表结构体启动 |
| `BOOT_MODE_MEMEORY` | 由指定内存地址读取分区表头启动 |

`BOOT_MODE_MEMEORY` 模式下需额外配置：

| 宏定义 | 说明 |
| :--- | :--- |
| `PARTITION_TABLE_BASE_OPID` | 读取固定存储区所使用的注册函数组 ID |
| `PARTITION_TABLE_BASE_ADDRESS` | 分区表在 Flash 中的固定存储地址 |
# 二、存储区分区
## 1、存储区分区结构体

```c
typedef struct {
    char name[PARTITION_NAME_MAX_LEN];   /* 分区名称 */
    PartitionType type;                  /* 分区类型 */
    uint32_t start_addr;                 /* 起始地址 */
    uint32_t size;                       /* 分区大小（字节） */
    PartitionAttr attributes;            /* 分区属性（位掩码） */
    uint32_t max_erase_count;            /* 分区最大擦除次数（0表示不限制） */
    ChecksumType_t data_checksum_type;   /* 分区内数据的校验类型 */
    uint32_t data_checksum_range;        /* 分区内数据的校验范围 */
    uint16_t crc;                        /* 分区条目的CRC16 CCITT校验值 */
} PartitionEntry_t;

typedef struct {
    uint32_t magic;        /* 魔术数：PARTITION_TABLE_MAGIC */
    uint32_t version;      /* 版本号 */
    uint32_t entry_count;  /* 有效分区表项数量 */
    uint32_t start_addr;   /* 存储区起始地址 */
    uint32_t end_addr;     /* 存储区结束地址 */
    uint32_t sector_size;  /* 单个扇区大小（字节） */
    uint32_t storage_type; /* 存储器类型：0-FLASH, 1-EEPROM, 2-FRAM */
    uint32_t device_id;    /* 设备ID，用于与硬件操作绑定（FlashEx_Operations_t.ID） */
    uint16_t crc;          /* 分区表头的CRC16 CCITT校验值 */
} PartitionTableHeader_t;

typedef struct {
    PartitionTableHeader_t header;
    PartitionEntry_t entries[MAX_PARTITION_COUNT];
} PartitionTable_t;
```

### PartitionTable_t（单个存储器分区描述结构体）

**作用**

`PartitionTable_t` 用来描述一个存储器内用户如何进行分区，包含有效分区数量、分区信息、存储区起止地址等属性。其地址范围必须全连续。如果一个存储芯片内的可存储地址不连续，应当按照两个存储器分别定义。

**成员**

#### PartitionTableHeader_t（存储器描述头）

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `magic` | `uint32_t` | 魔术数，值为 `PARTITION_TABLE_MAGIC` |
| `version` | `uint32_t` | 版本号 |
| `entry_count` | `uint32_t` | 有效分区表项数量 |
| `start_addr` | `uint32_t` | 存储区起始地址 |
| `end_addr` | `uint32_t` | 存储区结束地址 |
| `sector_size` | `uint32_t` | 单个扇区大小（字节） |
| `storage_type` | `uint32_t` | 存储器类型：`0`-FLASH, `1`-EEPROM, `2`-FRAM |
| `device_id` | `uint32_t` | 设备 ID，用于与硬件操作绑定（`FlashEx_Operations_t.ID`） |
| `crc` | `uint16_t` | 分区表头的 CRC16 CCITT 校验值（不含 crc 字段本身） |

#### PartitionEntry_t（单个分区描述）

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `name` | `char[]` | 分区名称，最大长度为 `PARTITION_NAME_MAX_LEN` |
| `type` | `PartitionType` | 分区类型，见 `PARTITION_TYPE_*` 宏定义 |
| `start_addr` | `uint32_t` | 分区起始地址 |
| `size` | `uint32_t` | 分区大小（字节） |
| `attributes` | `PartitionAttr` | 分区属性位掩码，见 `PARTITION_ATTR_*` 宏定义 |
| `max_erase_count` | `uint32_t` | 分区最大擦除次数（0 表示不限制） |
| `data_checksum_type` | `ChecksumType_t` | 分区内数据的校验类型：`NONE` / `CRC16` / `CRC32` |
| `data_checksum_range` | `uint32_t` | 参与校验的数据字节范围 |
| `crc` | `uint16_t` | 分区条目的 CRC16 CCITT 校验值（不含 crc 字段本身） |

**分区类型值**

| 宏定义 | 值 | 说明 |
| :--- | :--- | :--- |
| `PARTITION_TYPE_BOOTLOADER` | 0 | 引导加载器分区 |
| `PARTITION_TYPE_APPLICATION` | 1 | 应用程序分区 |
| `PARTITION_TYPE_PARAMETERS` | 2 | 参数分区 |
| `PARTITION_TYPE_FILESYSTEM` | 3 | 文件系统分区 |
| `PARTITION_TYPE_DATA` | 4 | 数据分区 |
| `PARTITION_TYPE_OTA` | 5 | OTA 升级分区 |
| `PARTITION_TYPE_CUSTOM` | 6 | 自定义分区 |

**分区属性标志位**

| 宏定义 | 说明 |
| :--- | :--- |
| `PARTITION_ATTR_READ` | 分区可读 |
| `PARTITION_ATTR_WRITE` | 分区可写 |
| `PARTITION_ATTR_EXEC` | 分区可执行 |
| `PARTITION_ATTR_SECURE` | 安全分区，需要认证 |
| `PARTITION_ATTR_BACKUP` | 备份分区 |
| `PARTITION_ATTR_OTA` | OTA 升级分区 |

## 2、启动方式

### BOOT_MODE_ARG（用户传入分区表启动）

**作用**

用户在代码中直接构造 `PartitionTable_t` 数组并传入，适合分区结构固定在固件内的场景。

**函数原型**

```c
Flash_InitResult_t FlashCN_Init(const PartitionTable_t* user_tables, uint32_t table_count);
```

**参数说明**

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `user_tables` | `const PartitionTable_t*` | 用户提供的分区表数组指针 |
| `table_count` | `uint32_t` | 分区表数量，不得超过 `PARAMETER_NVRAM_COUNT` |

**函数返回值**

```
FLASH_INIT_SUCCESS               /* 初始化成功 */
FLASH_INIT_ERROR_INVALID_MODE    /* user_tables为NULL或table_count为0或超出上限 */
FLASH_INIT_ERROR_NO_VALID_TABLE  /* 所有分区表拷贝均失败 */
```

### BOOT_MODE_MEMEORY（从 Flash 固定地址读取启动）

**作用**

从 Flash 中预先烧录的固定地址读取分区表，适合分区结构可在运行中更新的场景。调用前需已注册 `PARTITION_TABLE_BASE_OPID` 对应的设备操作集。

**函数原型**

```c
Flash_InitResult_t FlashCN_Init(void);
```

**函数返回值**

```
FLASH_INIT_SUCCESS               /* 初始化成功 */
FLASH_INIT_ERROR_NO_VALID_TABLE  /* 未注册对应设备，或所有分区表校验均失败 */
FLASH_INIT_ERROR_READ_FAILED     /* Flash 读取失败 */
```
# 三、抽象层 API 接口

flash_cn 通过 `FlashEx_Operations_t` 结构体将硬件操作与上层逻辑解耦，用户需要为每个存储设备实现一组操作函数并注册。

## 1、FlashEx_Operations_t（设备操作集）

| 成员 | 类型 | 说明 |
| :--- | :--- | :--- |
| `ID` | `uint8_t` | 设备 ID，与 `PartitionTableHeader_t.device_id` 对应 |
| `Init` | 函数指针 | 设备初始化 |
| `Deinit` | 函数指针 | 设备反初始化 |
| `Erase` | 函数指针 | 擦除操作，参数：`(addr, size, user_data)` |
| `Write` | 函数指针 | 写入操作，参数：`(addr, data, size, user_data)` |
| `Read` | 函数指针 | 读取操作，参数：`(addr, buffer, size, user_data)` |
| `GetTick` | 函数指针 | 获取系统时间戳（用于磨损均衡时序记录） |
| `CheckEmergency` | 函数指针 | 检查紧急状态（PVD 等），可为 NULL |
| `LogOutput` | 函数指针 | 日志输出回调，可为 NULL |
| `user_data` | `void*` | 透传给所有回调函数的用户数据指针 |

## 2、注册与管理函数

### FlashCN_OpInit

**作用**

批量注册 Flash 操作结构体数组，是最常用的设备注册入口。

**函数原型**

```c
Flash_InitResult_t FlashCN_OpInit(const FlashEx_Operations_t* operations, uint32_t op_count);
```

**函数返回值**

```
FLASH_INIT_SUCCESS             /* 至少注册成功一个设备 */
FLASH_INIT_ERROR_INVALID_MODE  /* operations为NULL，op_count为0，或超出PARAMETER_NVRAM_COUNT */
```

### FlashEx_RegisterDevice / FlashEx_UnregisterDevice

**作用**

注册或注销单个设备操作集。`Erase`、`Write`、`Read`、`GetTick` 四个函数指针为必填项，缺少任意一个注册将失败。

**函数原型**

```c
FLASH_Status FlashEx_RegisterDevice(const FlashEx_Operations_t* ops);
FLASH_Status FlashEx_UnregisterDevice(uint8_t id);
```

**函数返回值**

```
FLASH_COMPLETE                          /* 操作成功 */
FLASH_ERROR_INVALID_PARAM               /* ops为NULL，或ID越界，或必填函数指针为NULL */
FLASH_ERROR_DEVICE_ALREADY_REGISTERED   /* 该ID已被注册（注册时） */
FLASH_ERROR_DEVICE_NOT_FOUND            /* 该ID未注册（注销时） */
FLASH_ERROR_DEVICE_TABLE_FULL           /* 设备表已满 */
```

## 3、高层读写接口

初始化完成后，通过以下接口进行读写，内部会自动根据分区表判断存储类型（FLASH 需先擦后写，EEPROM/FRAM 直接写入）。

### FlashCN_WriteData

```c
FLASH_Status FlashCN_WriteData(uint8_t device_id, uint32_t addr, const void* data, uint32_t size);
```

### FlashCN_ReadData

```c
FLASH_Status FlashCN_ReadData(uint8_t device_id, uint32_t addr, void* buffer, uint32_t size);
```

### FlashCN_EraseData

```c
FLASH_Status FlashCN_EraseData(uint8_t device_id, uint32_t addr, uint32_t size);
```

**函数返回值（通用）**

```
FLASH_COMPLETE                /* 操作成功 */
FLASH_ERROR_INVALID_PARAM     /* 指针为NULL或size为0 */
FLASH_ERROR_DEVICE_NOT_FOUND  /* 未找到对应device_id的分区表或设备 */
```
# 四、第一区备份
 ==待补全==

# 五、第二区备份
 ==待补全==
# 六、磨损均衡
## 1、模式选择

通过 `flash_config.h` 中的 `WEAR_LEVELING_LEVEL` 宏选择运行模式：

| 模式 | 宏值 | 说明 |
| :--- | :--- | :--- |
| 轻量化模式 | `WEAR_LEVELING_LEVEL_LIGHT` | 简单轮询分配，不跟踪擦除计数，开销极小 |
| 全面管理模式 | `WEAR_LEVELING_LEVEL_FULL` | 跟踪每块擦除计数与访问时间，自动选择磨损最低的块，支持坏块标记与状态持久化 |

## 2、数据类型

### WearLevelingConfig_t

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `ID` | `uint8_t` | 方案 ID 号，范围 0 ~ `WEAR_LEVELING_COUNT-1` |
| `flash_device_id` | `uint8_t` | 对应的 Flash 设备 ID（与 `FlashEx_Operations_t.ID` 对应，全面管理模式必填） |
| `block_size` | `uint32_t` | 每个块区的大小（字节） |
| `total_blocks` | `uint32_t` | 用于磨损均衡的总块数 |
| `start_address` | `uint32_t` | 磨损均衡区域起始地址 |
| `max_erase_count` | `uint32_t` | 单块允许的最大擦除次数（0 表示不限制），轻量化模式下无意义 |
| `state_addr` | `uint32_t` | 磨损状态持久化存储地址（0 表示不自动保存），仅全面管理模式有效 |
| `erase_counts` | `uint32_t*` | 指向外部擦除次数数组（轻量化模式可选） |

### WearLevelingBlockInfo_t（全面管理模式内部使用）

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `erase_count` | `uint32_t` | 该块的累计擦除次数 |
| `last_access` | `uint32_t` | 最后一次访问的时间戳（由 `GetTick` 回调获取） |
| `is_bad` | `bool` | 是否为坏块 |

## 3、函数说明

### WearLeveling_Init

**作用**

注册一套磨损均衡方案。全面管理模式下，若 `state_addr != 0`，初始化完成后会自动从 Flash 加载历史磨损数据，防止重启后磨损记录丢失；首次上电 Flash 中无有效数据时加载失败被静默忽略。

**函数原型**

```c
WearLevelingStatus_t WearLeveling_Init(const WearLevelingConfig_t* config);
```

**参数说明**

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `config` | `const WearLevelingConfig_t*` | 方案配置结构体指针，该函数会做合法性检测 |
| `config->ID` | `uint8_t` | 方案编号 |
| `config->block_size` | `uint32_t` | 每个块区的大小，不得为 0 |
| `config->total_blocks` | `uint32_t` | 总块数，不得为 0 |

**函数返回值**

```
WEAR_LEVELING_SUCCESS              /* 初始化成功 */
WEAR_LEVELING_ERROR_INVALID_PARAM  /* config为NULL / ID越界 / block_size为0 / total_blocks为0 */
WEAR_LEVELING_ERROR_OUT_OF_MEMORY  /* 全面管理模式下内存分配失败 */
```

### WearLeveling_Deinit

**作用**

卸载已安装的磨损均衡方案，全面管理模式下会释放动态分配的块信息内存。

**函数原型**

```c
WearLevelingStatus_t WearLeveling_Deinit(uint8_t id);
```

**函数返回值**

```
WEAR_LEVELING_SUCCESS                /* 卸载成功 */
WEAR_LEVELING_ERROR_NOT_INITIALIZED  /* 方案未安装 */
WEAR_LEVELING_ERROR_INVALID_PARAM    /* id 越界 */
```

### WearLeveling_SelectBlock

**作用**

返回当前最适合写入的数据块序号。轻量化模式采用简单轮询；全面管理模式选择擦除次数最少的块。调用后内部索引自动推进。

**函数原型**

```c
WearLevelingStatus_t WearLeveling_SelectBlock(uint8_t id, uint32_t required_size, uint32_t* selected_block);
```

**参数说明**

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `id` | `uint8_t` | 方案编号 |
| `required_size` | `uint32_t` | 需要写入的数据大小（字节） |
| `selected_block` | `uint32_t*` | 输出：选中的块序号 |

**函数返回值**

```
WEAR_LEVELING_SUCCESS                /* 成功，selected_block已填写 */
WEAR_LEVELING_ERROR_NOT_INITIALIZED  /* 方案未安装 */
WEAR_LEVELING_ERROR_INVALID_PARAM    /* id越界 / required_size为0 / selected_block为NULL / 数据过大无法放下 */
WEAR_LEVELING_ERROR_BLOCK_NOT_FOUND  /* 找不到可用存储块（全面管理模式下所有块均为坏块时） */
```

### WearLeveling_SelectAddr

**作用**

与 `WearLeveling_SelectBlock` 逻辑完全一致，区别在于直接返回实际物理地址而非块序号，方便直接传入读写函数。

**函数原型**

```c
WearLevelingStatus_t WearLeveling_SelectAddr(uint8_t id, uint32_t required_size, uint32_t* addr);
```

**函数返回值**

同 `WearLeveling_SelectBlock`。

### WearLeveling_GetBlockAddress

**作用**

通过 `SelectBlock` 获取块序号后，将序号换算为实际地址并写回 `block_index` 参数。适合需要同时获取序号和地址的场景。

**函数原型**

```c
uint32_t WearLeveling_GetBlockAddress(uint8_t device_id, uint32_t required_size, uint32_t* block_index);
```

---

以下函数仅在 `WEAR_LEVELING_LEVEL >= WEAR_LEVELING_LEVEL_FULL` 时可用：

### WearLeveling_Write

**作用**

全自动写入接口。内部完成选块 → 擦除 → 写入 → 更新擦除计数 → 自动持久化状态的完整流程，调用方无需关心地址。

**函数原型**

```c
WearLevelingStatus_t WearLeveling_Write(uint8_t id, const void* data, uint32_t size);
```

**函数返回值**

```
WEAR_LEVELING_SUCCESS              /* 写入成功 */
WEAR_LEVELING_ERROR_INVALID_PARAM  /* 参数非法或擦除/写入底层失败 */
WEAR_LEVELING_ERROR_NOT_INITIALIZED
WEAR_LEVELING_ERROR_BLOCK_NOT_FOUND
```

### WearLeveling_Read

**作用**

从指定块序号读取数据，内部自动换算地址。

**函数原型**

```c
WearLevelingStatus_t WearLeveling_Read(uint8_t id, uint32_t block_index, void* buffer, uint32_t size);
```

**函数返回值**

```
WEAR_LEVELING_SUCCESS              /* 读取成功 */
WEAR_LEVELING_ERROR_INVALID_PARAM  /* 参数非法或底层读取失败 */
WEAR_LEVELING_ERROR_NOT_INITIALIZED
```

### WearLeveling_UpdateEraseCount

**作用**

手动更新指定块的擦除计数，并记录当前时间戳。`WearLeveling_Write` 内部会自动调用，轻量化模式下通常无需手动调用。

```c
WearLevelingStatus_t WearLeveling_UpdateEraseCount(uint8_t device_id, uint32_t block_index);
```

**函数返回值**

```
WEAR_LEVELING_SUCCESS                /* 更新成功 */
WEAR_LEVELING_ERROR_MAX_ERASE_EXCEEDED /* 已达到最大擦除次数限制 */
WEAR_LEVELING_ERROR_NOT_INITIALIZED
WEAR_LEVELING_ERROR_INVALID_PARAM
```

### WearLeveling_MarkBadBlock / WearLeveling_IsBadBlock

```c
WearLevelingStatus_t WearLeveling_MarkBadBlock(uint8_t device_id, uint32_t block_index);
WearLevelingStatus_t WearLeveling_IsBadBlock(uint8_t device_id, uint32_t block_index, bool* is_bad);
```

将指定块标记为坏块，或查询某块是否为坏块。坏块在 `SelectBlock` 中会被自动跳过。

### WearLeveling_GetStats

```c
WearLevelingStatus_t WearLeveling_GetStats(uint8_t device_id, uint32_t* total_blocks,
    uint32_t* bad_blocks, uint32_t* avg_erase_count, uint32_t* max_erase_count);
```

获取磨损均衡区域统计信息，可用于健康度监控。

### WearLeveling_SaveState / WearLeveling_LoadState

**作用**

将当前所有块的擦除计数和坏块标记序列化后写入 Flash 指定地址（或从中读取恢复），用于手动管理持久化时机。若配置了 `state_addr`，`WearLeveling_Write` 写入后会自动调用 `SaveState`，`WearLeveling_Init` 时会自动调用 `LoadState`。

```c
WearLevelingStatus_t WearLeveling_SaveState(uint8_t device_id, uint32_t storage_addr);
WearLevelingStatus_t WearLeveling_LoadState(uint8_t device_id, uint32_t storage_addr);
```

# 七、数据版本管理
 ==待补全==
# 八、紧急保存（PVD）
 ==待补全==
# 九、合法检测
 ==待补全==
# 十、自动日志
 ==待补全==
# 十一、系统支持
 ==待补全==
# 十二、存储加密
 ==待补全==
# 十三、使用案例

## 案例一：BOOT_MODE_ARG + 轻量化磨损均衡

适用场景：分区结构固化在固件中，仅需要简单的写入轮询保护 Flash 寿命。

**flash_config.h 配置**

```c
#define PARAMETER_NVRAM_COUNT    3
#define MAX_PARTITION_COUNT      16
#define PARTITION_NAME_MAX_LEN   16
#define CRC_LEVEL1               (0x01U)
#define ENABLE_WEAR_LEVELING
#define WEAR_LEVELING_LEVEL      WEAR_LEVELING_LEVEL_LIGHT
#define WEAR_LEVELING_COUNT      5
#define BOOT_MODE_ARG            (0x01U)
```

**示例代码**

```c
#include "flash_cn.h"
#include <string.h>

/* 模拟 Flash 存储（实际项目中由驱动替换） */
#define SECTOR_COUNT 10
#define SECTOR_SIZE  4096
static uint8_t flash_mem[SECTOR_COUNT][SECTOR_SIZE];

FLASH_Status MyFlash_Erase(uint32_t addr, uint32_t size, void* ud) {
    uint32_t s = (addr % 0x10000) / SECTOR_SIZE;
    uint32_t e = ((addr % 0x10000) + size - 1) / SECTOR_SIZE;
    for (uint32_t i = s; i <= e && i < SECTOR_COUNT; i++)
        memset(flash_mem[i], 0xFF, SECTOR_SIZE);
    return FLASH_COMPLETE;
}
FLASH_Status MyFlash_Write(uint32_t addr, const void* data, uint32_t size, void* ud) {
    addr %= 0x10000;
    memcpy(&flash_mem[addr / SECTOR_SIZE][addr % SECTOR_SIZE], data, size);
    return FLASH_COMPLETE;
}
FLASH_Status MyFlash_Read(uint32_t addr, void* buf, uint32_t size, void* ud) {
    addr %= 0x10000;
    memcpy(buf, &flash_mem[addr / SECTOR_SIZE][addr % SECTOR_SIZE], size);
    return FLASH_COMPLETE;
}
static uint32_t tick = 0;
uint32_t MyFlash_GetTick(void) { return tick++; }
FLASH_Status MyFlash_Init(void* ud) { memset(flash_mem, 0xFF, sizeof(flash_mem)); return FLASH_COMPLETE; }
void MyFlash_Deinit(void* ud) {}

/* 分区表 */
PartitionTable_t g_tables[PARAMETER_NVRAM_COUNT] = {
    {
        .header = {
            .magic        = PARTITION_TABLE_MAGIC,
            .version      = PARTITION_TABLE_VERSION,
            .entry_count  = 2,
            .start_addr   = 0x08000000,
            .end_addr     = 0x080FFFFF,
            .sector_size  = 4096,
            .storage_type = 0,   /* FLASH */
            .device_id    = 0,
        },
        .entries = {
            { .name = "Bootloader",   .type = PARTITION_TYPE_BOOTLOADER,  .start_addr = 0x08000000, .size = 0x00010000,
              .attributes = PARTITION_ATTR_READ | PARTITION_ATTR_EXEC },
            { .name = "Application", .type = PARTITION_TYPE_APPLICATION, .start_addr = 0x08010000, .size = 0x000F0000,
              .attributes = PARTITION_ATTR_READ | PARTITION_ATTR_WRITE | PARTITION_ATTR_EXEC },
        }
    }
    /* 其余槽位留空 */
};

int main(void) {
    /* 注册设备操作集 */
    FlashEx_Operations_t ops[] = {{
        .ID = 0, .Init = MyFlash_Init, .Deinit = MyFlash_Deinit,
        .Erase = MyFlash_Erase, .Write = MyFlash_Write,
        .Read = MyFlash_Read, .GetTick = MyFlash_GetTick,
    }};
    FlashCN_OpInit(ops, 1);

    /* 加载分区表 */
    FlashCN_Init(g_tables, PARAMETER_NVRAM_COUNT);

    /* 注册磨损均衡方案（轻量化模式，轮询 8 个块） */
    WearLevelingConfig_t wl = {
        .ID            = 0,
        .block_size    = 4096,
        .total_blocks  = 8,
        .start_address = 0x08010000,
        .max_erase_count = 0,  /* 不限制 */
    };
    WearLeveling_Init(&wl);

    /* 写入数据（手动选址） */
    uint8_t data[100];
    for (int i = 0; i < 100; i++) data[i] = i;

    uint32_t addr;
    WearLeveling_SelectAddr(0, sizeof(data), &addr);
    FlashCN_EraseData(0, addr, 4096);
    FlashCN_WriteData(0, addr, data, sizeof(data));

    /* 读取验证 */
    uint8_t buf[100];
    FlashCN_ReadData(0, addr, buf, sizeof(buf));

    return 0;
}
```

---

## 案例二：BOOT_MODE_ARG + 全面管理磨损均衡（自动写入 + 掉电保护）

适用场景：需要精确跟踪每块擦除次数，掉电重启后磨损历史不丢失，直接调用 `WearLeveling_Write` 完成全自动写入。

**flash_config.h 配置**

```c
#define PARAMETER_NVRAM_COUNT    3
#define MAX_PARTITION_COUNT      16
#define PARTITION_NAME_MAX_LEN   16
#define CRC_LEVEL1               (0x01U)
#define ENABLE_WEAR_LEVELING
#define WEAR_LEVELING_LEVEL      WEAR_LEVELING_LEVEL_FULL
#define WEAR_LEVELING_COUNT      5
#define BOOT_MODE_ARG            (0x01U)
```

**示例代码（仅展示磨损均衡部分，设备注册与分区初始化同案例一）**

```c
/* 全面管理模式配置
 * state_addr 指向一个独立扇区，用于持久化磨损计数
 * flash_device_id 与注册的 FlashEx_Operations_t.ID 对应 */
WearLevelingConfig_t wl = {
    .ID              = 0,
    .flash_device_id = 0,
    .block_size      = 4096,
    .total_blocks    = 16,
    .start_address   = 0x08020000,
    .max_erase_count = 10000,
    .state_addr      = 0x0801F000,  /* 持久化到此扇区，重启后自动恢复 */
};
WearLeveling_Init(&wl);  /* 若 state_addr 有有效数据，自动恢复历史擦除计数 */

/* 直接调用 Write，内部自动完成：选块 → 擦除 → 写入 → 更新计数 → 保存状态 */
uint8_t payload[200];
/* ... 填充 payload ... */
WearLeveling_Write(0, payload, sizeof(payload));

/* 读取时需先知道写入的块序号，可在写入前通过 SelectBlock 获取并记录 */
uint32_t block_index;
WearLeveling_SelectBlock(0, sizeof(payload), &block_index);
/* 注意：SelectBlock 会推进内部索引，实际项目中应在写入前调用并记录 block_index */

uint8_t read_buf[200];
WearLeveling_Read(0, block_index, read_buf, sizeof(read_buf));

/* 查询健康状态 */
uint32_t total, bad, avg_ec, max_ec;
WearLeveling_GetStats(0, &total, &bad, &avg_ec, &max_ec);
```