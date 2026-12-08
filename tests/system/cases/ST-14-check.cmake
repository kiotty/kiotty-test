# ST-14 (REQ-014): a failed pre condition ends the current TEST at KT_CHECK_PRECONDITION.
set(ARGS --filter ST_PRE_CHECKED)
set(EXPECT_EXIT 1)
set(STDOUT_ORDER "FAIL ST_PRE_CHECKED " "  PRE 1 ST_PRE_BROKEN \"깨진 준비\" at ")
set(STDOUT_HAS "flow_tests.cpp:")
set(STDERR_LACKS "AFTER_CHECK")
