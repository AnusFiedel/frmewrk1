#include "frmewrk/host_sim.h"

#if defined(__LINUX_x86_SIM__) || defined(__LINUX_RPi_SIM__) || \
    defined(__MACOS_x86_SIM__) || defined(__MACOS_M2_SIM__) || \
    defined(__WIN_x86_SIM__) || defined(__WIN_ARM_SIM__)

#include <stdio.h>
#include <string.h>

static uint32_t xorshift32(host_sim_t *sim)
{
    uint32_t value = sim->random_state;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    sim->random_state = value;
    return value;
}

void host_sim_init(host_sim_t *sim, uint32_t seed)
{
    if (sim == NULL) {
        return;
    }
    sim->random_state = seed == 0u ? UINT32_C(1) : seed;
#if defined(__LINUX_x86_SIM__) || defined(__LINUX_RPi_SIM__)
    sim->source = HOST_SIM_SOURCE_LINUX_SYSFS;
#elif defined(__MACOS_x86_SIM__) || defined(__MACOS_M2_SIM__)
    sim->source = HOST_SIM_SOURCE_MACOS;
#else
    sim->source = HOST_SIM_SOURCE_WINDOWS;
#endif
}

uint16_t host_sim_random_u16(host_sim_t *sim, uint16_t minimum,
                             uint16_t maximum)
{
    if (sim == NULL || minimum > maximum) {
        return 0u;
    }
    const uint32_t span = (uint32_t)maximum - minimum + 1u;
    return (uint16_t)(minimum + xorshift32(sim) % span);
}

static bool read_linux_cpu_temperature(int32_t *temperature_centi_c)
{
    FILE *file = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (file == NULL) {
        return false;
    }
    long milli_c;
    const int matched = fscanf(file, "%ld", &milli_c);
    fclose(file);
    if (matched != 1) {
        return false;
    }
    *temperature_centi_c = (int32_t)(milli_c / 10);
    return true;
}

bool host_sim_read_temperature_centi_c(host_sim_t *sim,
                                        int32_t *temperature_centi_c)
{
    if (sim == NULL || temperature_centi_c == NULL) {
        return false;
    }
#if defined(__LINUX_x86_SIM__) || defined(__LINUX_RPi_SIM__)
    if (read_linux_cpu_temperature(temperature_centi_c)) {
        return true;
    }
#endif
    *temperature_centi_c =
        (int32_t)host_sim_random_u16(sim, 1800u, 2800u);
    return true;
}

bool host_sim_read_humidity_percent_x100(host_sim_t *sim,
                                         uint16_t *humidity_percent_x100)
{
    if (sim == NULL || humidity_percent_x100 == NULL) {
        return false;
    }
    *humidity_percent_x100 = host_sim_random_u16(sim, 3000u, 7000u);
    return true;
}

bool host_sim_read_current_microamp(host_sim_t *sim,
                                    uint32_t *current_microamp)
{
    if (sim == NULL || current_microamp == NULL) {
        return false;
    }
    *current_microamp =
        (uint32_t)host_sim_random_u16(sim, 4000u, 20000u) * 1000u;
    return true;
}

bool host_sim_read_digital(host_sim_t *sim, bool *level)
{
    if (sim == NULL || level == NULL) {
        return false;
    }
    *level = (xorshift32(sim) & 1u) != 0u;
    return true;
}

#endif
