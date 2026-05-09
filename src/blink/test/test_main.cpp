/**
 * @file test/blink/test_main.cpp
 * @brief On-target Unity test that exercises BlinkSubsystem and walks through
 *        the assertion families you'll use most often.
 * @author Claude Code
 * @date 5/8/26
 * 
 * This was written to serve as a reference, not to provide actual functionality to anything
 * 
 * NOTE: This file was COMPLETELY AI-GENERATED. Review before relying on it.
 *
 * Run from the src/blink project directory:
 *     pio test -e esp32dev-test
 *
 * The PlatformIO test runner uploads this binary to the ESP32, opens the
 * serial port, and parses Unity's output back into pass/fail counts.
 */
#include <Arduino.h>
#include <BlinkSubsystem.h>
#include <unity.h>

// ---------------------------------------------------------------------------
// Fixture state
// ---------------------------------------------------------------------------
// Allocated in setup() so we can construct after Serial is up. Heap-allocated
// (rather than a global) so each test that needs a fresh instance can reset.
static BlinkSubsystem* g_blink = nullptr;
static uint32_t g_setup_calls = 0;

/**
 * setUp() runs before every RUN_TEST(). Use it to reset shared state so tests
 * don't leak side effects into each other. tearDown() runs after each test.
 */
void setUp(void) { g_setup_calls++; }
void tearDown(void) { /* nothing to clean up per-test here */ }

// ---------------------------------------------------------------------------
// 1. Boolean assertions
// ---------------------------------------------------------------------------
void test_boolean_assertions(void) {
  TEST_ASSERT_TRUE(1 == 1);
  TEST_ASSERT_FALSE(1 == 2);
  TEST_ASSERT(2 + 2 == 4);  // generic truthy check
}

// ---------------------------------------------------------------------------
// 2. Integer equality, inequality, and range
// ---------------------------------------------------------------------------
void test_integer_assertions(void) {
  TEST_ASSERT_EQUAL_INT(42, 42);
  TEST_ASSERT_NOT_EQUAL(42, 43);
  TEST_ASSERT_GREATER_THAN(0, 5);
  TEST_ASSERT_LESS_OR_EQUAL(10, 10);
  TEST_ASSERT_INT_WITHIN(/*delta=*/2, /*expected=*/100, /*actual=*/101);
}

// ---------------------------------------------------------------------------
// 3. Hex / bitmask assertions — handy for register and flag checks
// ---------------------------------------------------------------------------
void test_hex_and_bitmask_assertions(void) {
  uint32_t flags = 0xDEADBEEF;
  TEST_ASSERT_EQUAL_HEX32(0xDEADBEEF, flags);
  TEST_ASSERT_BITS_HIGH(0x0000000F, flags);  // low nibble of 0xEF is all set
  TEST_ASSERT_BIT_HIGH(0, flags);            // bit 0 is 1
}

// ---------------------------------------------------------------------------
// 4. Floating-point: never compare with ==, always with a delta
// ---------------------------------------------------------------------------
void test_float_assertions(void) {
  float measured = 3.14159f;
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.14159f, measured);
  TEST_ASSERT_EQUAL_FLOAT(3.14159f, measured);  // uses default tolerance
}

// ---------------------------------------------------------------------------
// 5. Strings and pointers
// ---------------------------------------------------------------------------
void test_string_and_pointer_assertions(void) {
  const char* greeting = "hello";
  TEST_ASSERT_NOT_NULL(greeting);
  TEST_ASSERT_EQUAL_STRING("hello", greeting);
  TEST_ASSERT_EQUAL_STRING_LEN("help", "helping", 4);
}

// ---------------------------------------------------------------------------
// 6. Arrays
// ---------------------------------------------------------------------------
void test_array_assertions(void) {
  const int expected[] = {1, 2, 3, 4};
  int actual[] = {1, 2, 3, 4};
  TEST_ASSERT_EQUAL_INT_ARRAY(expected, actual, 4);
}

// ---------------------------------------------------------------------------
// 7. Messages, fail, ignore
// ---------------------------------------------------------------------------
void test_messages_and_control(void) {
  TEST_MESSAGE("This message prints alongside the test result.");
  TEST_ASSERT_EQUAL_INT_MESSAGE(7, 7, "Custom failure message if it didn't.");

  // TEST_FAIL_MESSAGE("...") aborts the current test as failed.
  // TEST_IGNORE_MESSAGE("...") marks the test as ignored — useful for WIP.
  // (Both intentionally not invoked here so the suite still passes.)
}

// ---------------------------------------------------------------------------
// 8. setUp() bookkeeping — proves the fixture hook actually runs
// ---------------------------------------------------------------------------
void test_setup_hook_ran(void) {
  TEST_ASSERT_GREATER_THAN_UINT32(0, g_setup_calls);
}

// ---------------------------------------------------------------------------
// 9. BlinkSubsystem: construction + init on hardware
// ---------------------------------------------------------------------------
void test_blink_construction(void) {
  TEST_ASSERT_NOT_NULL_MESSAGE(g_blink, "BlinkSubsystem failed to allocate");
}

void test_blink_init_succeeds(void) {
  TEST_ASSERT_TRUE_MESSAGE(g_blink->init(),
                           "BlinkSubsystem::init() returned false");
}

// ---------------------------------------------------------------------------
// 10. BlinkSubsystem: spawn the FreeRTOS task and confirm the LED toggles
// ---------------------------------------------------------------------------
void test_blink_task_runs_and_toggles_led(void) {
  BaseType_t rc = g_blink->startTask();
  TEST_ASSERT_EQUAL_MESSAGE(pdPASS, rc, "xTaskCreatePinnedToCore failed");
  TEST_ASSERT_NOT_NULL(g_blink->getTaskHandle());

  // Subsystem was constructed with delayMs=50, so several toggles should have
  // happened by 300 ms. digitalRead on an OUTPUT pin returns the latched
  // state, which is what we want.
  int initial = digitalRead(LED_BUILTIN);
  delay(300);
  int later = digitalRead(LED_BUILTIN);

  // If both samples happen to land on the same phase, sample once more.
  if (initial == later) {
    delay(75);
    later = digitalRead(LED_BUILTIN);
  }
  TEST_ASSERT_NOT_EQUAL_MESSAGE(initial, later,
                                "LED pin never toggled after startTask()");
}

// ---------------------------------------------------------------------------
// 11. Cheap sanity check that the heap isn't trashed
// ---------------------------------------------------------------------------
void test_free_heap_is_reasonable(void) {
  uint32_t free_heap = ESP.getFreeHeap();
  TEST_ASSERT_GREATER_THAN_UINT32(20000, free_heap);
}

// ---------------------------------------------------------------------------
// Arduino entry points — PlatformIO's Unity runner expects setup()/loop().
// ---------------------------------------------------------------------------
void setup() {
  // Give the host time to attach the serial monitor before output starts.
  // Without this delay the first few lines of the report can be lost.
  delay(2000);
  Serial.begin(115200);

  g_blink =
      new BlinkSubsystem(Subsystem::BaseSetup{"blink", 4096, 1, 1, 500});

  UNITY_BEGIN();
  RUN_TEST(test_boolean_assertions);
  RUN_TEST(test_integer_assertions);
  RUN_TEST(test_hex_and_bitmask_assertions);
  RUN_TEST(test_float_assertions);
  RUN_TEST(test_string_and_pointer_assertions);
  RUN_TEST(test_array_assertions);
  RUN_TEST(test_messages_and_control);
  RUN_TEST(test_setup_hook_ran);
  RUN_TEST(test_blink_construction);
  RUN_TEST(test_blink_init_succeeds);
  RUN_TEST(test_blink_task_runs_and_toggles_led);
  RUN_TEST(test_free_heap_is_reasonable);
  UNITY_END();
}

void loop() {
  // Test runner is single-shot; idle here so the task keeps blinking visibly.
  delay(1000);
}
