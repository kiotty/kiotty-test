# ST-35 (REQ-059): a file in the place of a folder stops the run before any TEST, with one reason line.
set(SETUP_FILES out)
set(ARGS --output out/run.ktf)
set(EXPECT_EXIT 2)
set(STDOUT_LINES 0)
set(STDERR_HAS "kiotty-test: cannot open output file\n")
set(STDERR_COUNT "1:\n")
