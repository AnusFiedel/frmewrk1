#ifndef FRMEWRK_FRAME_RX_TASK_H
#define FRMEWRK_FRAME_RX_TASK_H

#include "frmewrk/frame.h"

void frame_rx_task(void *argument);
void app_on_frame(const frame_t *frame);
#ifdef __MAC_L2__
void app_on_bus_activity(uint32_t now_ms);
#endif

#endif
