# ST-32 (REQ-056): with --keep-values the passed CRITERIA keeps its values in the test file, not in the report.
set(ARGS --filter ST_KEEP_* --keep-values --output kept.ktf)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=2 passed=1 failed=1\n" " expected=4 actual=3\n")
set(STDOUT_LACKS "ST_KEEP_PASS" "actual=12")
set(STDOUT_LINES 4)
set(DUMP_FILE kept.ktf)
set(DUMP_HAS "CRITERIA ST_KEEP_PASS 1 SUCCESS actual=\"12\" expected=\"20\" expected2=\"\" delta=\"\""
    "CRITERIA ST_KEEP_FAIL 1 FAIL actual=\"3\" expected=\"4\" expected2=\"\" delta=\"\"")
