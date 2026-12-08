# ST-07 (REQ-007): the six comparisons pass and fail as expected for an equal value and a value one larger.
set(ARGS --filter ST_COMPARE_*)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=12 passed=6 failed=6\n"
    "FAIL ST_COMPARE_NOT_EQUAL_SAME " "FAIL ST_COMPARE_LARGER_SAME " "FAIL ST_COMPARE_SMALLER_SAME "
    "FAIL ST_COMPARE_EQUAL_ABOVE " "FAIL ST_COMPARE_SMALLER_ABOVE " "FAIL ST_COMPARE_NO_MORE_ABOVE ")
set(STDOUT_COUNT "6:\nFAIL ")
