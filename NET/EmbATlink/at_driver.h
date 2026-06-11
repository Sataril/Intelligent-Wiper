#ifndef AT_DRIVER_H
#define AT_DRIVER_H

#include <stdint.h>
#include "at_port.h"

extern const at_cmd_config_t at_cmd_table[AT_CMD_LAST];
extern const char *at_monitor_key_table[AT_MONITOR_LAST];

void     at_init(void);
void     at_clear_recv_buffer(uint8_t lun);
void     at_uart_recv_handler(uint8_t lun, const uint8_t *data, uint16_t len);
char    *at_get_recv_buffer(uint8_t lun);
uint8_t  at_get_monitor_match_index(uint8_t lun);
uint8_t  at_cmd_format_send_and_recv(uint8_t lun, char **recv_buffer,
                                     at_cmd_id_e cmd_id, char *format, ...);

#endif
