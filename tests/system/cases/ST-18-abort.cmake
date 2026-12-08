# ST-18 (REQ-018): right after a STEP is entered, the test file shows it as DOING, even when the process dies there.
set(ARGS --output abort.ktf)
set(EXPECT_EXIT CRASH)
set(DUMP_FILE abort.ktf)
set(DUMP_ORDER "TEST ST_ABORT RUNNING" "STEP ST_ABORT 1 DOING" "STEP ST_ABORT 1 SUCCESS" "STEP ST_ABORT 2 DOING\nRECORDS ")
set(DUMP_HAS "INCOMPLETE_BYTES 0")
