# ST-20 (REQ-020): when every TEST passes, the report is one line.
set(ARGS --suite ST_PASSING)
set(EXPECT_EXIT 0)
set(STDOUT_HAS "RESULT total=4 passed=4 failed=0\n")
set(STDOUT_LINES 1)
