# ST-21 (REQ-021): when failed values do not fit in the 1 MiB value buffer, the report cuts the value that did not
# fit with ... and ends with a NOTE line; the test file still has both values in full (CR-012).
# actual is kept first (614400 bytes), so expected gets the rest of the buffer and is cut.
set(ARGS --output buffer.ktf)
set(EXPECT_EXIT 1)
string(REPEAT "v" 614399 BIG_HEAD)
set(STDOUT_HAS "...\" actual=\"${BIG_HEAD}1\"\n")
set(STDOUT_LACKS "${BIG_HEAD}2")
set(STDOUT_ORDER "FAIL ST_BUFFER_FULL " " expected=\"v" "NOTE value buffer full (1048576 bytes), raise RunOptions::value_buffer_bytes\n")
set(DUMP_FILE buffer.ktf)
set(DUMP_HAS "CRITERIA ST_BUFFER_FULL 1 FAIL actual=\"\"${BIG_HEAD}1\"\" expected=\"\"${BIG_HEAD}2\"\"")
