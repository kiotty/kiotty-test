# ST-15 (REQ-015): a POST_CONDITION runs after its direct and indirect users; it fails without its body when its target failed.
set(ARGS --filter ST_POST_* --output post.ktf)
set(EXPECT_EXIT 1)
set(STDOUT_ORDER "FAIL ST_POST_X POST " "  SKIPPED target failed\n")
set(STDERR_LACKS "POST_X_BODY")
set(DUMP_FILE post.ktf)
set(DUMP_ORDER "TEST ST_POST_C SUCCESS" "POST ST_POST_A RUNNING" "POST ST_POST_A SUCCESS")
set(DUMP_HAS "TEST ST_POST_FAILING_USER FAIL" "POST ST_POST_X FAIL")
set(DUMP_COUNT "1:POST ST_POST_A RUNNING" "0:POST ST_POST_X RUNNING")
