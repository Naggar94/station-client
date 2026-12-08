#ifndef TEST_CONNECTION_TO_MOCK_H
#define TEST_CONNECTION_TO_MOCK_H

int test_connection_to_mock(void);

int send_ping(void);
int send_temp_metric(void);
int send_battery_metric(void);
int send_uptime_metric(void);
int send_rstcnt_metric(void);

#endif