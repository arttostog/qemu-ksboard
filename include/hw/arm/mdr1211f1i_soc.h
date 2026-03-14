#ifndef HW_ARM_MDR1221F1I_H
#define HW_ARM_MDR1221F1I_H

#include "hw/arm/armv7m.h"
#include "qom/object.h"
#include "hw/core/clock.h"

#define TYPE_MDR1211F1I "mdr1211f1i"
OBJECT_DECLARE_SIMPLE_TYPE(MDR1211F1IState, MDR1211F1I)

#define FLASH_BASE_ADDRESS 0x08000000
#define FLASH_SIZE (128 * 1024)

#define SRAM_BASE_ADDRESS 0x20000000
#define SRAM_SIZE (32 * 1024)

struct MDR1211F1IState {
    SysBusDevice parent_object;
    ARMv7MState armv7m;

    // USART list
    // SPI list

    MemoryRegion sram;
    MemoryRegion flash;
    MemoryRegion flash_alias;

    Clock *system_clock;
    Clock *reference_clock;
};

#endif