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
  TEST_ASSERT_EQUAL(Status::OutOfRange, classify(5, 2500, 0));
  TEST_ASSERT_EQUAL(Status::OutOfRange, classify(5, -2500, 0));
  TEST_ASSERT_EQUAL(Status::Unavailable, classify(5, 50, STALE_MS));
  TEST_ASSERT_EQUAL(Status::Ok, classify(5, 50, 0));  // recupera
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_power_is_v_times_i_with_sign);
  RUN_TEST(test_status_transitions);
  return UNITY_END();
}
