# Flash Library - AI Coding Guidelines

## Architecture Overview
This is an embedded C library for flash memory management on ARM Cortex-M microcontrollers. The library provides hardware abstraction through function pointer registration and supports dynamic partition table loading with integrity verification.

**Key Components:**
- `flash_exapi.h/c`: Multi-device flash operation management - users register hardware-specific operations (erase/write/read) via `FlashEx_Operations_t`
- `flash_partition.h/c`: Partition table management with CRC16 CCITT validation, magic number verification (0x55AA5A5A), and version control
- `flash_advance.h/c`: High-level initialization supporting different boot modes (BOOT_MODE_ARG for user-provided tables, BOOT_MODE_RECOVERY for flash-stored tables)

## Coding Patterns

### Hardware Abstraction
Always use the registration pattern for hardware operations:
```c
FlashEx_Operations_t ops = {
    .ID = device_id,
    .Erase = MyHardware_Erase,  // Required
    .Write = MyHardware_Write,  // Required  
    .Read = MyHardware_Read,    // Required
    .GetTick = MyHardware_GetTick,  // Required
    .Init = MyHardware_Init,
    .Deinit = MyHardware_Deinit,
    .CheckEmergency = NULL,
    .LogOutput = MyLog_Function,
    .user_data = &my_context
};
FlashEx_RegisterDevice(&ops);
```

### Error Handling
Use specific FLASH_Status/PartitionStatus_t enums instead of generic error codes. Always validate parameters at function entry:
```c
if (param == NULL || size == 0) {
    return FLASH_ERROR_INVALID_PARAM;
}
```

### Data Integrity
- Partition tables include CRC16 CCITT checksum calculated over the entire structure
- Magic number validation: `header.magic == PARTITION_TABLE_MAGIC`
- Version compatibility check: `(version >> 24) == (PARTITION_TABLE_VERSION >> 24)`

### Memory Layout
- `PartitionTable_t` contains `PartitionTableHeader_t` followed by `PartitionEntry_t[MAX_PARTITION_COUNT]`
- Structures are 32-bit aligned for embedded compatibility
- Use `PartitionAttr` bitmasks for partition properties (READ=0x01, WRITE=0x02, EXEC=0x04, SECURE=0x08, etc.)

## Build System
- Primary development uses Visual Studio 2022 (v143 toolset) for Windows testing
- Production builds require ARM GCC toolchain (`arm-none-eabi-gcc`) for Cortex-M targets
- Configure VS project properties for GCC: set platform toolset to "GCC for Windows", add include paths, set optimization (-Os) and CPU flags (-mcpu=cortex-m4)
- Post-build event example: `"C:\Program Files (x86)\GNU Tools ARM Embedded\bin\arm-none-eabi-ar.exe" rcs "$(OutDir)MyLibrary.a" @(ObjectFiles)`

## Configuration
Key constants in `flash_config.h`:
- `MAX_PARTITION_COUNT = 16`
- `PARTITION_NAME_MAX_LEN = 16` 
- `PARAMETER_NVRAM_COUNT = 3` (max registered devices)
- `PARTITION_TABLE_MAGIC = 0x55AA5A5A`

## File Organization
- Headers use `#pragma once` guards with detailed Doxygen comments
- Implementation files include their own headers first
- Global variables prefixed with `g_` (e.g., `g_device_operations`)
- Static functions for internal use, extern for public API

## Boot Modes
- **ARG Mode**: `Flash_Init_Advanced(const PartitionTable_t* user_tables, uint32_t count)` - loads from user-provided array
- **RECOVERY Mode**: `Flash_Init_Advanced(void)` - loads from fixed flash address with validation

Reference: `flash_advance.h` for mode-specific initialization functions.</content>
<parameter name="filePath">d:\workcode\flash\falsh\.github\copilot-instructions.md