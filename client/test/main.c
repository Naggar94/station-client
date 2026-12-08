#include "test_timestamp_helper.h"
#include "test_byte_order.h"
#include "test_tcp_client.h"
#include "test_command_builder.h"
#include "test_packet_builder.h"
#include "test_connection_to_mock.h"
#include "app_config.h"
#include <stdio.h>
#include <stdbool.h>

int main(void)
{
    int failures = 0;
    int temp_failures = 0;

    //Timestamp Helper Tests
    temp_failures += test_timestamp_formatting();
    temp_failures += test_timestamp_now();
    if (temp_failures == 0) {
        printf("Timestamp Tests passed\n");
    }
    failures += temp_failures;
    temp_failures = 0;

    //Byte Order Tests
    temp_failures += test_byte_order_writes();
    temp_failures += test_byte_order_reads();
    temp_failures += test_byte_order_float();
    if (temp_failures == 0) {
        printf("Byte Order Tests passed\n");
    }
    failures += temp_failures;
    temp_failures = 0;

    //TCP Client Tests
    temp_failures += test_tcp_client_round_trip();
    if (temp_failures == 0) {
        printf("TCP Client Tests passed\n");
    }
    failures += temp_failures;
    temp_failures = 0;

    //Command Builder Tests
    temp_failures += test_command_helpers();
    temp_failures += test_command_init();
    temp_failures += test_command_serialize();
    temp_failures += test_command_deserialize();
    temp_failures += test_command_metric_value();
    if (temp_failures == 0) {
        printf("Command Builder Tests passed\n");
    }
    failures += temp_failures;
    temp_failures = 0;

    //Packet Builder Tests
    temp_failures += test_frame_crc32();
    temp_failures += test_frame_init_and_serialize();
    temp_failures += test_frame_deserialize();
    temp_failures += test_frame_errors();
    if (temp_failures == 0) {
        printf("Packet Builder Tests passed\n");
    }
    failures += temp_failures;
    temp_failures = 0;

    if (ENABLE_INTEGRATION_TESTS) {
        temp_failures += test_connection_to_mock();
        if (temp_failures == 0) {
            printf("Integration Tests passed\n");
        }
        failures += temp_failures;
        temp_failures = 0;
    }

    if (failures != 0) {
        fprintf(stderr, "%d test(s) failed\n", failures);
        return 1;
    }

    printf("All tests passed\n");
    return 0;
}