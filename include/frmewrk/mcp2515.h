#ifndef FRMEWRK_MCP2515_H
#define FRMEWRK_MCP2515_H

#include "frmewrk/config.h"

#ifdef __MCP2515__

#include "hardware/spi.h"

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    MCP2515_MODE_NORMAL,
    MCP2515_MODE_SLEEP,
    MCP2515_MODE_LOOPBACK,
    MCP2515_MODE_LISTEN_ONLY,
    MCP2515_MODE_CONFIGURATION
} mcp2515_mode_t;

typedef enum {
    MCP2515_RECEIVE_ERROR = -1,
    MCP2515_RECEIVE_NO_FRAME = 0,
    MCP2515_RECEIVE_FRAME = 1
} mcp2515_receive_result_t;

typedef struct {
    uint32_t id;
    uint8_t dlc;
    bool extended;
    bool remote;
    uint8_t data[8];
} mcp2515_frame_t;

typedef struct {
    spi_inst_t *spi;
    uint8_t miso_pin;
    uint8_t sck_pin;
    uint8_t mosi_pin;
    uint8_t cs_pin;
    uint32_t spi_baud_rate;
    uint8_t cnf1;
    uint8_t cnf2;
    uint8_t cnf3;
    mcp2515_mode_t mode;
} mcp2515_config_t;

typedef struct {
    mcp2515_config_t config;
    bool initialized;
} mcp2515_t;

bool mcp2515_init(mcp2515_t *controller,
                  const mcp2515_config_t *config);
bool mcp2515_set_mode(mcp2515_t *controller, mcp2515_mode_t mode);
bool mcp2515_send(mcp2515_t *controller, const mcp2515_frame_t *frame);
mcp2515_receive_result_t mcp2515_receive(mcp2515_t *controller,
                                         mcp2515_frame_t *frame);
bool mcp2515_deinit(mcp2515_t *controller);

#endif

#endif
