# ST-05 (REQ-005): the STEP whose CRITERIA failed is FAIL and the next STEP stays TO_DO.
set(ARGS --filter ST_STEP_FAIL --output fail.ktf)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=1 passed=0 failed=1\n")
set(DUMP_FILE fail.ktf)
set(DUMP_ORDER "STEP ST_STEP_FAIL 1 DOING" "CRITERIA ST_STEP_FAIL 1 FAIL" "STEP ST_STEP_FAIL 1 FAIL" "TEST ST_STEP_FAIL FAIL")
set(DUMP_LACKS "\nSTEP ST_STEP_FAIL 2 ")
