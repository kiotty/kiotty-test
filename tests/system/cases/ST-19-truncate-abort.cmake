# ST-19 (REQ-019): a file of a killed run reads without error at every cut.
set(ARGS --output abort.ktf)
set(EXPECT_EXIT CRASH)
set(DUMP_FILE abort.ktf)
set(DUMP_MODE --truncate-all)
set(DUMP_HAS "TRUNCATE_OK ")
