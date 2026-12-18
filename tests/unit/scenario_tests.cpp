// Tests that call scenarios (UT-76, UT-77, UT-78, UT-86). The scenarios are defined in this file, before their callers.
#include "kiotty_test.hpp"

volatile bool scenario_flag = true;

KT_TEST(SC_ENV_01, "The scenario environment is ready.") {
    KT_STEP(1, "Nothing to prepare.") {
    }
}

KT_SCENARIO(Shared, int value) {
    auto environment = KT_PRE_CONDITION(SC_ENV_01);
    KT_CHECK_PRECONDITION(1, environment);
    KT_STEP(1, "The scenario starts.") {
    }
    KT_STEP(1, 2, "The scenario goes one level down.") {
    }
    KT_CRITERIA_EQUAL(1, "The value is zero.", value, 0);
    KT_CRITERIA_TRUE(2, "The scenario reaches its end.", true);
}

KT_SCENARIO(Silent) {
    KT_STEP(1, "The silent scenario has one step.") {
    }
}

KT_TEST(SC_A_01, "A test calls a scenario as 2 after its own step.") {
    KT_STEP(1, "The test has its own step.") {
    }
    KT_RUN_SCENARIO(2, Shared, 0);
}

KT_TEST(SC_B_01, "A test calls one scenario twice, and the second call fails.") {
    KT_RUN_SCENARIO(1, Shared, 0);
    KT_RUN_SCENARIO(3, Shared, 1);
}

KT_TEST(SC_P_01, "A passed scenario continues with the next step.") {
    KT_RUN_SCENARIO(1, Shared, 0);
    KT_STEP(3, "The test goes on after the scenario.") {
    }
}

KT_TEST(SC_F_01, "A failed scenario ends the test.") {
    KT_RUN_SCENARIO(1, Shared, 7);
    KT_STEP(3, "The test never comes here.") {
    }
}

KT_TEST(SC_D_01, "Scenarios in branches that do not run are listed.") {
    if (scenario_flag) {
        KT_RUN_SCENARIO(2, Silent);
    } else {
        KT_RUN_SCENARIO(3, Silent);
    }
    if (false) {
        KT_RUN_SCENARIO(4, Silent);
    }
}
