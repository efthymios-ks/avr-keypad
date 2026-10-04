#include "unity.h"
#include "keypad.h"
#include "keypad_config.h"
#include "keypad_internal.h"

void setUp(void) {}
void tearDown(void) {}


// Decode: first entry of the default 4x4 map is '1'.
static void decode_top_left_should_be_1(void)
{
    TEST_ASSERT_EQUAL_UINT8((uint8_t)'1', (uint8_t)keypad_decode(0, 0));
}

// Decode: bottom-right of the default 4x4 map is 'D' (plan §8.7).
static void decode_bottom_right_should_be_D(void)
{
    TEST_ASSERT_EQUAL_UINT8((uint8_t)'D', (uint8_t)keypad_decode(3, 3));
}

// Decode: out-of-range row returns NONE.
static void decode_out_of_range_row_should_be_none(void)
{
    TEST_ASSERT_EQUAL_UINT8((uint8_t)KEYPAD_KEY_NONE, (uint8_t)keypad_decode(KEYPAD_ROWS, 0));
}

// Decode: out-of-range column returns NONE.
static void decode_out_of_range_col_should_be_none(void)
{
    TEST_ASSERT_EQUAL_UINT8((uint8_t)KEYPAD_KEY_NONE, (uint8_t)keypad_decode(0, KEYPAD_COLS));
}

// Reset the debouncer by draining it with KEYPAD_DEBOUNCE_TICKS of NONE.
static void drain_to_none(void)
{
    for (uint8_t i = 0; i < KEYPAD_DEBOUNCE_TICKS; i++) {
        keypad_tick_sampled(KEYPAD_KEY_NONE);
    }
}

// Debounce: a key appears only after KEYPAD_DEBOUNCE_TICKS consecutive samples.
static void debounce_should_report_after_n_ticks(void)
{
    keypad_init();

    // Need DEBOUNCE_TICKS - 1 samples to not report yet.
    for (uint8_t i = 0; i < (uint8_t)(KEYPAD_DEBOUNCE_TICKS - 1); i++) {
        keypad_tick_sampled('5');
        TEST_ASSERT_EQUAL_UINT8((uint8_t)KEYPAD_KEY_NONE, (uint8_t)keypad_get_key());
    }
    keypad_tick_sampled('5');
    TEST_ASSERT_EQUAL_UINT8((uint8_t)'5', (uint8_t)keypad_get_key());
    TEST_ASSERT_TRUE(keypad_is_pressed());
}

// Debounce: a stray different sample resets the counter but does not displace
// the still-stable key.
static void debounce_should_ignore_single_bounce(void)
{
    keypad_init();
    for (uint8_t i = 0; i < KEYPAD_DEBOUNCE_TICKS; i++) {
        keypad_tick_sampled('7');
    }
    TEST_ASSERT_EQUAL_UINT8((uint8_t)'7', (uint8_t)keypad_get_key());

    // One stray sample of a different key, then two more of the original.
    keypad_tick_sampled('9');
    TEST_ASSERT_EQUAL_UINT8((uint8_t)'7', (uint8_t)keypad_get_key());
    keypad_tick_sampled('7');
    TEST_ASSERT_EQUAL_UINT8((uint8_t)'7', (uint8_t)keypad_get_key());
    keypad_tick_sampled('7');
    TEST_ASSERT_EQUAL_UINT8((uint8_t)'7', (uint8_t)keypad_get_key());
}

// Release: holding then releasing causes keypad_get_key() to report NONE once
// enough release ticks have been seen.
static void debounce_release_should_report_none(void)
{
    keypad_init();
    for (uint8_t i = 0; i < KEYPAD_DEBOUNCE_TICKS; i++) {
        keypad_tick_sampled('A');
    }
    TEST_ASSERT_EQUAL_UINT8((uint8_t)'A', (uint8_t)keypad_get_key());

    drain_to_none();
    TEST_ASSERT_EQUAL_UINT8((uint8_t)KEYPAD_KEY_NONE, (uint8_t)keypad_get_key());
    TEST_ASSERT_FALSE(keypad_is_pressed());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(decode_top_left_should_be_1);
    RUN_TEST(decode_bottom_right_should_be_D);
    RUN_TEST(decode_out_of_range_row_should_be_none);
    RUN_TEST(decode_out_of_range_col_should_be_none);
    RUN_TEST(debounce_should_report_after_n_ticks);
    RUN_TEST(debounce_should_ignore_single_bounce);
    RUN_TEST(debounce_release_should_report_none);
    return UNITY_END();
}
