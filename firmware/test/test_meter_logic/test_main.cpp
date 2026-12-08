#include <string.h>
#include <unity.h>
#include "meter_logic.h"
using namespace meter;

void setUp() {}
void tearDown() {}

void test_power_is_v_times_i_with_sign() {
  TEST_ASSERT_FLOAT_WITHIN(0.001, 250.0, power_mw(5.0f, 50.0f));
  TEST_ASSERT_FLOAT_WITHIN(0.001, -250.0, power_mw(5.0f, -50.0f));
}

void test_status_transitions() {
  TEST_ASSERT_EQUAL(Status::Ok, classify(5, 50, 0));
  TEST_ASSERT_EQUAL(Status::Ok, classify(5, -50, 100));
  TEST_ASSERT_EQUAL(Status::OutOfRange, classify(27, 50, 0));
  TEST_ASSERT_EQUAL(Status::OutOfRange, classify(5, 1700, 0));
  TEST_ASSERT_EQUAL(Status::OutOfRange, classify(5, -1700, 0));
  TEST_ASSERT_EQUAL(Status::Unavailable, classify(5, 50, STALE_MS));
  TEST_ASSERT_EQUAL(Status::Ok, classify(5, 50, 0));  // recupera
}

void test_raw_conversion() {
  TEST_ASSERT_FLOAT_WITHIN(0.001, 5.0, bus_v(5000));                 // 625 cuentas * 8 mV
  TEST_ASSERT_FLOAT_WITHIN(0.01, 50.0, shunt_ma(1000));              // 125 cuentas * 40 µV / 0.1 Ω
  TEST_ASSERT_FLOAT_WITHIN(0.01, -50.0, shunt_ma((uint16_t)-1000));  // corriente inversa
}

static Reading mk(float v, float ma, float mw, Status st) {
  Reading r;
  r.voltage_v = v; r.current_ma = ma; r.power_mw = mw; r.status = st;
  return r;
}

void test_csv_and_json() {
  Reading r[N_CH];
  r[0] = mk(5.0f, 50.0f, 250.0f, Status::Ok);
  r[1] = mk(3.9f, -10.0f, -39.0f, Status::Ok);  // r[2] queda Unavailable
  char b[512];
  csv_row(b, sizeof b, r, 1000);
  TEST_ASSERT_EQUAL_STRING("1000,5.000,50.0,250.0,ok,3.900,-10.0,-39.0,ok,,,,unavailable\n", b);
  json_all(b, sizeof b, r, 1000, 5);
  TEST_ASSERT_NOT_NULL(strstr(b, "\"load\":{\"voltage_v\":null"));
  TEST_ASSERT_NOT_NULL(strstr(b, "\"bat\":{\"voltage_v\":3.900,\"current_ma\":-10.0"));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_power_is_v_times_i_with_sign);
  RUN_TEST(test_status_transitions);
  RUN_TEST(test_raw_conversion);
  RUN_TEST(test_csv_and_json);
  return UNITY_END();
}
