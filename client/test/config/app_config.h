#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#ifndef GROUND_STATION_HOST
#define GROUND_STATION_HOST "127.0.0.1"
#endif

#ifndef COMMAND_PORT
#define COMMAND_PORT 5001
#endif

#ifndef ACK_PORT
#define ACK_PORT 5002
#endif

#ifndef RESPONSE_PORT
#define RESPONSE_PORT 5003
#endif

#ifndef CONNECT_TIMEOUT_MS
#define CONNECT_TIMEOUT_MS 10000
#endif

#ifndef RESPONSE_WAIT_TIME
#define RESPONSE_WAIT_TIME 10000
#endif

#ifndef ACK_WAIT_TIME
#define ACK_WAIT_TIME 3000
#endif

#ifndef TEST_SERVER_PORT
#define TEST_SERVER_PORT 8089
#endif

#ifndef ENABLE_INTEGRATION_TESTS
#define ENABLE_INTEGRATION_TESTS true
#endif

#endif