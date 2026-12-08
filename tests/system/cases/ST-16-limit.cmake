# ST-16 (REQ-016): 64 suites are refused before any TEST runs.
set(ARGS)
set(EXPECT_EXIT 2)
set(STDERR_HAS "kiotty-test: more than 63 suites\n")
set(STDOUT_LACKS "RESULT")
