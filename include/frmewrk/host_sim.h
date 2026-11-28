#ifndef FRMEWRK_HOST_SIM_H
#define FRMEWRK_HOST_SIM_H

#include "frmewrk/config.h"

#if defined(__LINUX_x86_SIM__) || defined(__LINUX_RPi_SIM__) || \
    defined(__MACOS_x86_SIM__) || defined(__MACOS_M2_SIM__) || \
    defined(__WIN_x86_SIM__) || defined(__WIN_ARM_SIM__)

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    HOST_SIM_SOURCE_RANDOM = 0,
    HOST_SIM_SOURCE_LINUX_SYSFS,
    HOST_SIM_SOURCE_MACOS,
    HOST_SIM_SOURCE_WINDOWS
} host_sim_source_t;

typedef struct {
    uint32_t random_state;
    host_sim_source_t source;
} host_sim_t;

void host_sim_init(host_sim_t *sim, uint32_t seed);
uint16_t host_sim_random_u16(host_sim_t *sim, uint16_t minimum,
                             uint16_t maximum);
bool host_sim_read_temperature_centi_c(host_sim_t *sim,
                                        int32_t *temperature_centi_c);
bool host_sim_read_humidity_percent_x100(host_sim_t *sim,
                                         uint16_t *humidity_percent_x100);
bool host_sim_read_current_microamp(host_sim_t *sim,
                                    uint32_t *current_microamp);
bool host_sim_read_digital(host_sim_t *sim, bool *level);

#endif

#endif
