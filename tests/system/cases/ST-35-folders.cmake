# ST-35 (REQ-059): missing parent folders of --output are made.
set(ARGS --filter ST_REPORT --output out/a/b/run.ktf)
set(EXPECT_EXIT 1)
set(DUMP_FILE out/a/b/run.ktf)
set(DUMP_HAS "END_RUN ")
