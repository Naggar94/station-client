#ifndef FRAME_COMPOSER_H
#define FRAME_COMPOSER_H

#include <stddef.h>
#include <stdint.h>

#include "metric_config.h"
#include "packet_builder.h"

frame_status_t frame_compose_ping(uint32_t correlation_id,
                                  uint32_t sequence,
                                  uint8_t *out_buffer,
                                  size_t out_buffer_capacity,
                                  size_t *out_serialized_len);

frame_status_t frame_compose_metric(uint32_t correlation_id,
                                    metric_id_t metric_id,
                                    uint32_t sequence,
                                    uint8_t *out_buffer,
                                    size_t out_buffer_capacity,
                                    size_t *out_serialized_len);

#endif