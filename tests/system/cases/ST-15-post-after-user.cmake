# ST-15 (REQ-015): the POST_CONDITION of A also waits for a failing user of A.
set(ARGS --filter ST_POST_* --output post.ktf)
set(EXPECT_EXIT 1)
set(DUMP_FILE post.ktf)
set(DUMP_ORDER "TEST ST_POST_FAILING_USER FAIL" "POST ST_POST_A RUNNING")
