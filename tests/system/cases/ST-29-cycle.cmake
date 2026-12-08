# ST-29 (REQ-039): a cycle of pre conditions is an error before any TEST runs.
set(ARGS --output cycle.ktf)
set(EXPECT_EXIT 2)
set(STDERR_HAS "kiotty-test: cyclic pre condition\n")
set(STDERR_LACKS "BODY_RAN")
set(STDOUT_LACKS "RESULT")
