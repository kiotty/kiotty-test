# ST-35 (REQ-059, Windows): a Korean folder name is made as it is.
set(ARGS --filter ST_REPORT --output 결과/run.ktf)
set(EXPECT_EXIT 1)
set(DUMP_FILE 결과/run.ktf)
set(DUMP_HAS "END_RUN ")
