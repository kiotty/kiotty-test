# ST-19 (REQ-019): reading only past the remembered offset in two parts equals reading at once.
set(ARGS --output full.ktf)
set(EXPECT_EXIT 1)
set(DUMP_FILE full.ktf)
set(DUMP_MODE --split-all)
set(DUMP_HAS "SPLIT_OK ")
