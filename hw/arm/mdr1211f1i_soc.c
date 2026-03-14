#include "qemu/osdep.h"
#include "qapi/error.h"
#include "qemu/module.h"
#include "hw/core/boards.h"
#include "hw/core/qdev-properties.h"
#include "hw/core/qdev-clock.h"
#include "system/address-spaces.h"
#include "hw/misc/unimp.h"
#include "system/system.h"
#include "hw/arm/boot.h"
#include "hw/arm/machines-qom.h"
#include "hw/arm/mdr1211f1i_soc.h"

#define SYSTEM_CLOCK_FREQUENCY 8000000ULL

static void mdr1211f1i_soc_init(MachineState *machine) {
    Clock *system_clock;
    DeviceState *device_state;

    system_clock = clock_new(OBJECT(machine), "SYSCLK");
    clock_set_hz(system_clock, SYSTEM_CLOCK_FREQUENCY);

    device_state = qdev_new(TYPE_MDR1211F1I);
    object_property_add_child(OBJECT(machine), "soc", OBJECT(device_state));
    qdev_connect_clock_in(device_state, "sysclk", system_clock);
    sysbus_realize_and_unref(SYS_BUS_DEVICE(device_state), &error_fatal);

    armv7m_load_kernel(
        MDR1211F1I(device_state)->armv7m.cpu, machine->kernel_filename, 0, FLASH_SIZE
    );
}

static void mdr1211f1i_machine_init(MachineClass *machine_class) {
    machine_class->desc = TYPE_MDR1211F1I;
    machine_class->init = mdr1211f1i_soc_init;
    machine_class->default_cpu_type = ARM_CPU_TYPE_NAME("cortex-m3");
}

DEFINE_MACHINE_ARM(TYPE_MDR1211F1I, mdr1211f1i_machine_init);

static void mdr1211f1i_initfn(Object *object) {
    MDR1211F1IState* state = MDR1211F1I(object);

    object_initialize_child(object, "armv7m", &state->armv7m, TYPE_ARMV7M);

    state->system_clock = qdev_init_clock_in(DEVICE(state), "sysclk", NULL, NULL, 0);
    state->reference_clock = qdev_init_clock_in(DEVICE(state), "refclk", NULL, NULL, 0);
}

static void mdr1211f1i_soc_realize(DeviceState *device_state_mcu, Error **error_pointer) {
    MDR1211F1IState* state = MDR1211F1I(device_state_mcu);
    DeviceState* armv7m; // device_state
    //SysBusDevice* bus_device;

    MemoryRegion* system_memory = get_system_memory();

    clock_set_mul_div(state->reference_clock, 8, 1);
    clock_set_source(state->reference_clock, state->system_clock);

    memory_region_init_rom(
        &state->flash, OBJECT(device_state_mcu), "MDR1211F1I.flash", FLASH_SIZE, &error_fatal
    );

    memory_region_init_alias(
        &state->flash_alias, OBJECT(device_state_mcu), "MDR1211F1I.flash.alias", &state->flash, 0, FLASH_SIZE
    );

    memory_region_add_subregion(system_memory, FLASH_BASE_ADDRESS, &state->flash);
    memory_region_add_subregion(system_memory, 0, &state->flash_alias);

    memory_region_init_ram(&state->sram, NULL, "MDR1211F1I.sram", SRAM_SIZE, &error_fatal);
    memory_region_add_subregion(system_memory, SRAM_BASE_ADDRESS, &state->sram);


    armv7m = DEVICE(&state->armv7m);
    qdev_prop_set_uint32(armv7m, "num-irq", 47); // 48
    qdev_prop_set_uint8(armv7m, "num-prio-bits", 4);
    qdev_prop_set_string(armv7m, "cpu-type", ARM_CPU_TYPE_NAME("cortex-m3"));
    qdev_prop_set_bit(armv7m, "enable-bitband", true);
    qdev_connect_clock_in(armv7m, "cpuclk", state->system_clock);
    qdev_connect_clock_in(armv7m, "refclk", state->reference_clock);
    object_property_set_link(OBJECT(&state->armv7m), "memory", OBJECT(get_system_memory()), &error_abort);

    if (!sysbus_realize(SYS_BUS_DEVICE(&state->armv7m), error_pointer))
        return;

    // UART
    // SPI
    // DEVICES
}

static void mdr1211f1i_soc_class_init(ObjectClass *object_class, const void *data)
{
    DeviceClass *device_class = DEVICE_CLASS(object_class);

    device_class->realize = mdr1211f1i_soc_realize;
}

static const TypeInfo mdr1211f1i_info = {
    .name          = TYPE_MDR1211F1I,
    .parent        = TYPE_SYS_BUS_DEVICE,
    .instance_size = sizeof(struct MDR1211F1IState),
    .instance_init = mdr1211f1i_initfn,
    .class_init    = mdr1211f1i_soc_class_init,
};

static void mdr1211f1i_types(void)
{
    type_register_static(&mdr1211f1i_info);
}

type_init(mdr1211f1i_types);