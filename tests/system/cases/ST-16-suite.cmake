# ST-16 (REQ-016): choosing a suite runs its TESTs and the pre and post conditions they need, nothing else.
set(ARGS --suite ST_FILE_SUITE --output suite.ktf)
set(EXPECT_EXIT 0)
set(STDOUT_HAS "RESULT total=4 passed=4 failed=0\n")
set(DUMP_FILE suite.ktf)
set(DUMP_HAS "TEST ST_FILE_01 RUNNING" "TEST ST_FILE_02 RUNNING" "TEST ST_CTX_01 RUNNING" "POST ST_CTX_01 RUNNING")
set(DUMP_COUNT "4: RUNNING")
