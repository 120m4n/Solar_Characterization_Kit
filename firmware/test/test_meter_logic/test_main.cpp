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

// Registro de flash: 16 bytes crudos -> la misma fila CSV que las lecturas en vivo.
void test_record_to_csv() {
  TEST_ASSERT_EQUAL(16, sizeof(Rec));
  Rec q = {1000, {5000, 4000, 5000}, {1000, (uint16_t)-1000, 20000}};  // load: 2500 cuentas = 1000 mA
  Reading r[N_CH];
  rec_readings(q, r);
  char b[256];
  csv_row(b, sizeof b, r, q.t_ms);
  TEST_ASSERT_EQUAL_STRING("1000,5.000,50.0,250.0,ok,4.000,-50.0,-200.0,ok,5.000,1000.0,5000.0,ok\n", b);
  q.shunt[2] = 32760;  // fondo de escala
  rec_readings(q, r);
  TEST_ASSERT_EQUAL(Status::OutOfRange, r[2].status);
}

void test_log_names() {
  uint32_t e = 0;
  TEST_ASSERT_TRUE(parse_log_name("1800000000.bin", e));
  TEST_ASSERT_EQUAL_UINT32(1800000000u, e);
  const char* bad[] = {"", "x.bin", "180000000.bin", "1800000000.csv", "1800000000.bin/..", "../800000000.bin",
                       "18000000000.bin", "9999999999.bin"};
  for (const char* n : bad) TEST_ASSERT_FALSE_MESSAGE(parse_log_name(n, e), n);
}

void test_csv_preamble() {
  char b[256];
  csv_preamble(b, sizeof b, 1800000000u, "9.9");
  char want[256];
  snprintf(want, sizeof want, "# shunt_ohm=0.10,fw=9.9,t0=2027-01-15T08:00:00Z\n%s", CSV_HEADER);
  TEST_ASSERT_EQUAL_STRING(want, b);
}

// Promedio de las lecturas de un intervalo: conserva fracciones de LSB y nunca esconde una fuera de rango.
void test_average() {
  Avg a;
  uint16_t bus[N_CH] = {5000, 4000, 5000}, sh[N_CH] = {1000, (uint16_t)-1000, 1000};
  a.add(bus, sh);
  uint16_t bus2[N_CH] = {5008, 4000, 5000}, sh2[N_CH] = {1008, (uint16_t)-1008, 32760};  // load fuera de rango
  a.add(bus2, sh2);
  a.add(bus2, sh);  // load vuelve a la normalidad dentro del intervalo
  Rec q;
  a.take(q);
  Reading r[N_CH];
  rec_readings(q, r);
  TEST_ASSERT_FLOAT_WITHIN(0.001, 5.005, r[0].voltage_v);    // 625, 626, 626 cuentas
  TEST_ASSERT_FLOAT_WITHIN(0.05, -50.133, r[1].current_ma);  // -125, -126, -125 (paso guardado: 0,05 mA)
  TEST_ASSERT_EQUAL(Status::OutOfRange, r[2].status);
  a.add(bus, sh);  // take() reinicia
  a.take(q);
  TEST_ASSERT_EQUAL_UINT16(1000, q.shunt[2]);
  TEST_ASSERT_EQUAL_UINT16((uint16_t)-1000, q.shunt[1]);
}

void test_oled_text() {
  Reading r;
  r.voltage_v = 18.2f; r.current_ma = 1250.f; r.status = Status::Ok;
  char b[32];
  oled_row(b, sizeof b, 'P', r);
  TEST_ASSERT_EQUAL_STRING("P 18.20V +1250mA", b);
  TEST_ASSERT_LESS_OR_EQUAL(21, (int)strlen(b));
  r.status = Status::Unavailable;
  oled_row(b, sizeof b, 'B', r);
  TEST_ASSERT_LESS_OR_EQUAL(21, (int)strlen(b));
  r.status = Status::Ok; r.power_mw = 22750.f;
  oled_pw(b, sizeof b, 'P', r);
  TEST_ASSERT_EQUAL_STRING("P  +22.75 W", b);
  TEST_ASSERT_EQUAL_STRING("Red no visible", wifi_reason(1));
  TEST_ASSERT_EQUAL_STRING("", wifi_tip(4));
}

void test_net_list() {
  Net a[5] = {{"B", -70}, {"", -10}, {"A", -50}, {"B", -40}, {"C", -90}};
  int n = rank_nets(a, 5);
  TEST_ASSERT_EQUAL(3, n);
  TEST_ASSERT_EQUAL_STRING("B", a[0].ssid);  // el duplicado conserva la mejor señal
  TEST_ASSERT_EQUAL(-40, a[0].rssi);
  TEST_ASSERT_EQUAL_STRING("C", a[2].ssid);
  char o[40];
  url_escape(o, sizeof o, "iPhone d'Ana\xE2\x80\x99");
  TEST_ASSERT_EQUAL_STRING("iPhone%20d%27Ana%E2%80%99", o);
  TEST_ASSERT_TRUE(press_kind(300) == Press::Short && press_kind(900) == Press::Long && press_kind(10) == Press::None);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_power_is_v_times_i_with_sign);
  RUN_TEST(test_status_transitions);
  RUN_TEST(test_raw_conversion);
  RUN_TEST(test_csv_and_json);
  RUN_TEST(test_record_to_csv);
  RUN_TEST(test_log_names);
  RUN_TEST(test_csv_preamble);
  RUN_TEST(test_average);
  RUN_TEST(test_oled_text);
  RUN_TEST(test_net_list);
  return UNITY_END();
}
