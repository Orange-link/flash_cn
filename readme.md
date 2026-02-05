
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
# 前言
flash_cn库是一个对于掉电数据的管理库，基于可裁剪化的设计，让用户可以通过配置文件根据自己的需求，在轻量化，安全性，稳定性以及功能性中权衡取舍，轻松配置出适应自己的掉电数据管理方案，本库的开发对象并非是某个型号或者类型的非易失存储器，而是嵌入式系统中基于非易失存储器的数据管理本身。
该文档对flash_cn的所有用户可用的外部接口均做了说明，但用户如果只想直接使用，那么可以直接查看文章最后的使用案例，案例中描述了基本的使用场景并提供了已经完成的配置文件和示例代码，用于实际项目中的快速开发。
flash_cn的命名思路来自于comprehensive和nano，指全面功能性的内存管理机制和全面可裁剪的轻量化设计，恰巧cn也是china的缩写，同时也不也容易与用户自定义的相关命名重复，因此采用了flash_cn的命名
# 一、可裁剪配置

 **作用**

flash_config.h是用户在使用flash_cn前必须关注的一个配置文件，通过对其中宏定义的管控，可以剪切用户不需要的模块或者选择需要的应用场景

 **说明**
flash_config.h是flash_cn实现功能配置的关键文件，如果没有该文件，flash_cn会按照最轻量化的模式执行

 **通用配置项**
# 二、存储区分区
## 1、存储区分区结构体
存储区分区的结构体如下

```
/**
* @brief 单个存储器描述结构
*/
typedef struct {
    char name[PARTITION_NAME_MAX_LEN];  /* 分区名称 */
    PartitionType type;                /* 分区类型 */
    uint32_t start_addr;                 /* 起始地址 */
    uint32_t size;                       /* 分区大小（字节） */
    PartitionAttr attributes;                 /* 分区属性（位掩码） */
} PartitionEntry_t;

/**
* @brief 分区表头结构（使用CRC16 CCITT）//考虑兼容性64位对齐
*/
typedef struct {
    uint32_t magic;                      /* 魔术数：PARTITION_TABLE_MAGIC */
    uint32_t version;                    /* 版本号 */
    uint32_t entry_count;                /* 有效分区表项数量 */
    uint16_t crc;                      /* 整个分区表的CRC16 CCITT校验值 */
    uint32_t start_addr;               /* 存储区起始地址 */
    uint32_t end_addr;               /* 存储区结束地址 */
    
} PartitionTableHeader_t;


/**
* @brief 分区表结构
*/
typedef struct {
    PartitionTableHeader_t header;       /* 分区表头 */
    PartitionEntry_t entries[MAX_PARTITION_COUNT]; /* 分区表项数组 */
} PartitionTable_t;
```

### PartitionTable_t（单个存储器分区描述结构体）

**作用**

PartitionTable_t是用来描述一个存储器内，用户是如何进行分区的结构体，它包含了有效分区数量，有效分区信息，存储区起始与结束的地址等等关于一个存储器的属性信息，其地址必须是全连续的，如果一个存储芯片内的可存储地址不连续，那么应当按照两个存储器进行分别定义

**说明**
 
PartitionTable_t是flash_cn用于获取分区管理的数据结构，用户需要按照该数据结构进行存储区分区描述，它拥有PartitionTableHeader_t和PartitionEntry_t两个成员，其中PartitionTableHeader_t是描述存储器的物理属性与分区情况，PartitionEntry_t则是描述单个分区的起始地址、尺寸大小、数据版本等属性信息。

**成员**
#### PartitionTableHeader_t（单个存储器描述结构体头）

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `magic` | `uint32_t` | 魔术数，值为`PARTITION_TABLE_MAGIC` |
| `version` | `uint32_t` | 版本号 |
| `entry_count` | `uint32_t` | 有效分区表项数量 |
| `start_addr` | `uint32_t` | 存储区起始地址 |
| `end_addr` | `uint32_t` | 存储区结束地址 |
| `sector_size` | `uint32_t` | 单个扇区大小（字节） |
| `storage_type` | `uint32_t` | 存储器类型：`0`-FLASH, `1`-EEPROM, `2`-FRAM |
| `device_id` | `uint32_t` | 设备ID，用于与硬件操作绑定（`FlashEx_Operations_t.ID`） |
| `crc` | `uint16_t` | 整个分区表的CRC16 CCITT校验值 |

#### PartitionEntry_t（单个分区描述结构体头）
| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `name` | `char[]` | 分区名称，最大长度为`PARTITION_NAME_MAX_LEN` |
| `type` | `PartitionType` | 分区类型 |
| `start_addr` | `uint32_t` | 分区的起始地址 |
| `size` | `uint32_t` | 分区大小（字节） |
| `attributes` | `PartitionAttr` | 分区属性（位掩码） |
| `max_erase_count` | `uint32_t` | 分区最大擦除次数（0表示不限制） |
| `data_checksum_type` | `ChecksumType_t` | 分区内数据的校验类型 |
| `data_checksum_range` | `uint32_t` | 分区内数据的校验范围 |
## 2、启动方式
 ==待补全==
# 三、抽象层API接口
  ==待补全==
# 四、第一区备份
 ==待补全==

# 五、第二区备份
 ==待补全==
# 六、磨损均衡
## 磨损均衡配置项
### 磨损次数记录
会通过一片存储区域管理磨损次数记录，保证每次写入都会在最优的写入地址
### 自动地址调整
会无效写入函数传入的地址，直接根据要写入的数据块自动优化地址
## 数据类型
### WearLevelingConfig_t
| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `ID` | `uint32_t` | 用户定义的方案ID号 |
| `block_size` | `uint32_t` | 每个块区的大小 |
| `total_blocks` | `uint32_t` | 用于磨损均衡的总块数 |
| `start_address` | `uint32_t` | 起始地址 |
| `max_erase_count` | `uint32_t` | 单块允许的最大擦除次数（0表示不限制），在轻量化管理下，该参数无意义 |
| `erase_counts` | `uint32_t` | 起始地址 |
## 函数说明
### WearLeveling_Init

**作用**

WearLeveling_Init的作用是用于用户想要自己去定制自己的磨损均衡方案。
flash_cn内部不会对该函数进行调用，flash_cn内部会根据用户填入的PartitionTable_t参数自动进行磨损均衡处理。

**说明**

WearLeveling_Init函数的函数原型为WearLevelingStatus_t WearLeveling_Init(const WearLevelingConfig_t* config)，调用后会将传入参数写入内部一个静态数组。

**参数说明**

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `config` | `WearLevelingConfig_t` | 用户定义的方案配置，后续逻辑会依靠该结构体运行 |
| `config->ID` | `uint8_t` | 方案编号，该函数会做合法性检测 |
| `config->block_size` | `uint32_t` | 每个块区的大小，该函数会做合法性检测 |
| `config->total_blocks` | `uint32_t` | 用于磨损均衡的总块数，该函数会做合法性检测 |

**函数返回值**

```
WEAR_LEVELING_SUCCESS 				/**< 初始化成功 */
WEAR_LEVELING_ERROR_INVALID_PARAM	/**< 可能原因如下
									 1. config->ID大于WEAR_LEVELING_COUNT
									 2. config传入了空结构体
									 3. block_size为0
									 4. total_blocks为0
									*/
```

### WearLeveling_Deinit
**作用**

WearLeveling_Deinit的作用是卸载用户已经安装的磨损均衡方案。
flash_cn内部不会对该函数进行调用。

**说明**

WearLeveling_Deinit函数的函数原型为WearLevelingStatus_t WearLeveling_Deinit(uint8_t id)，调用后会将对应ID的磨损均衡方案卸载

**参数说明**

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `id` | `unt8_t` |  用户已经安装的磨损均衡方案编号|

**函数返回值**

```
WEAR_LEVELING_SUCCESS 				/**< 初始化成功 */
WEAR_LEVELING_ERROR_NOT_INITIALIZED	/**< 方案未安装 */
WEAR_LEVELING_ERROR_INVALID_PARAM	/**< 可能原因如下
									 1. id大于WEAR_LEVELING_COUNT
									*/
```


**WearLeveling_SelectBlock**
**作用**

WearLeveling_SelectBlock的作用是返回当前该写入的数据块位置。
flash_cn内部不会对该函数进行调用。

**说明**

WearLeveling_SelectBlock函数的函数原型为WearLevelingStatus_t WearLeveling_SelectBlock(uint8_t id, uint32_t required_size, uint32_t* selected_block)，调用后会更新对应方案的索引位置，并返回当前该写入的位置

**参数说明**

| 参数名 | 数据类型 | 说明 |
| :--- | :--- | :--- |
| `id` | `unt8_t` |  用户已经安装的磨损均衡方案编号|

**函数返回值**

```
WEAR_LEVELING_SUCCESS 				/**< 初始化成功 */
WEAR_LEVELING_ERROR_NOT_INITIALIZED	/**< 方案未安装 */
WEAR_LEVELING_ERROR_INVALID_PARAM	/**< 可能原因如下
									 1. id大于WEAR_LEVELING_COUNT
									 2. required_size为0
									 3. selected_block为空
									 4. required_size过大，整个区域都无法放下
									*/
WEAR_LEVELING_ERROR_BLOCK_NOT_FOUND	 /**< 找不到可用存储块*/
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
 ==待补全==