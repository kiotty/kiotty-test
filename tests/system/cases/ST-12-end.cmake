# ST-12 (REQ-012): a TEST without environment passes without KT_SUCCESS; one that declares an environment fails.
set(ARGS --filter ST_END_*)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=2 passed=1 failed=1\n" "FAIL ST_END_MISSING " "  MISSING_ENVIRONMENT test ended without KT_SUCCESS(value) at ")
set(STDOUT_LACKS "FAIL ST_END_PLAIN ")
