# ST-19 (REQ-019): a full test file cut in record headers, bodies and boundaries reads up to the last whole record.
set(ARGS --output full.ktf)
set(EXPECT_EXIT 1)
set(DUMP_FILE full.ktf)
set(DUMP_MODE --truncate-all)
set(DUMP_HAS "TRUNCATE_OK ")
