# ST-28 (REQ-038): TRUE passes for true; FALSE fails for true.
set(ARGS --filter ST_BOOL_*)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=2 passed=1 failed=1\n" "FAIL ST_BOOL_FALSE " "  CRITERIA 1 IS_FALSE ")
set(STDOUT_COUNT "1:\nFAIL ")
