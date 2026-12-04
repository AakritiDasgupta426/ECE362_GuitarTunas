#pragma once
#include "logic.h"

typedef enum {
    TEST_NONE,
    TEST_ADC,
    TEST_SERVO,
    TEST_LCD,
    TEST_SD,
    TEST_FULL
} TestMode;

void test_init(void);
void test_loop(TestMode mode);
