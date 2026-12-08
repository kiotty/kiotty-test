# ST-20 (REQ-020): with two failed TESTs, the report is the summary line and two failure blocks only.
set(ARGS --suite ST_TWO_FAILURES)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=5 passed=3 failed=2\n" "FAIL ST_BOOL_FALSE " "FAIL ST_STEP_FAIL ")
set(STDOUT_COUNT "2:\nFAIL ")
set(STDOUT_LACKS "ST_ID_A" "ST_ID_B" "ST_BOOL_TRUE")
