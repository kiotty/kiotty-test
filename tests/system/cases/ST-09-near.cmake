# ST-09 (REQ-009): when the difference equals delta, NEAR passes and STRICTLY_NEAR fails (integers and doubles).
set(ARGS --filter ST_DELTA_*)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=3 passed=1 failed=2\n" "FAIL ST_DELTA_STRICT " "FAIL ST_DELTA_STRICT_FLOAT ")
set(STDOUT_COUNT "2:\nFAIL ")
