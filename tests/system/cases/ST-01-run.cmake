# ST-01 (REQ-001): the two TESTs run and appear with their ID and summary in the report and the test file.
set(ARGS --filter ST_ID_* --output ids.ktf)
set(EXPECT_EXIT 0)
set(STDOUT_HAS "RESULT total=2 passed=2 failed=0\n")
set(DUMP_FILE ids.ktf)
set(DUMP_HAS "DEFINE_TEST ST_ID_A \"첫째\"" "DEFINE_TEST ST_ID_B \"둘째\"" "TEST ST_ID_A SUCCESS" "TEST ST_ID_B SUCCESS")
