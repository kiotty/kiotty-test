# ST-13 (REQ-013): a pre condition TEST defined below its users runs first and once, even when not selected.
set(ARGS --filter ST_PRE_USER_* --output pre.ktf)
set(EXPECT_EXIT 0)
set(STDOUT_HAS "RESULT total=3 passed=3 failed=0\n")
set(DUMP_FILE pre.ktf)
set(DUMP_ORDER "TEST ST_PRE_BASE RUNNING" "TEST ST_PRE_USER_1 RUNNING" "TEST ST_PRE_USER_2 RUNNING")
set(DUMP_COUNT "1:TEST ST_PRE_BASE RUNNING")
