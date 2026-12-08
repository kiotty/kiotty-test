# ST-11 (REQ-011): the environment given by KT_SUCCESS reaches its user and is released after all TESTs in reverse order.
set(ARGS --filter ST_ENV_*)
set(EXPECT_EXIT 0)
set(STDOUT_HAS "RESULT total=3 passed=3 failed=0\n")
set(STDERR_ORDER "USER_DONE\n" "RELEASE 8\n" "RELEASE 7\n")
set(STDERR_COUNT "2:RELEASE ")
