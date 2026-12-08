# ST-08 (REQ-008): the four ranges pass and fail as expected at low and at high.
set(ARGS --filter ST_RANGE_*)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=8 passed=4 failed=4\n"
    "FAIL ST_RANGE_OPEN_LOW " "FAIL ST_RANGE_HALF_CLOSED_LOW " "FAIL ST_RANGE_OPEN_HIGH " "FAIL ST_RANGE_HALF_OPEN_HIGH ")
set(STDOUT_COUNT "4:\nFAIL ")
