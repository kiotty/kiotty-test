# ST-32 (REQ-056): without --keep-values the passed CRITERIA has four empty values; the report is the same as ST-32-keep.
set(ARGS --filter ST_KEEP_* --output plain.ktf)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=2 passed=1 failed=1\n" " expected=4 actual=3\n")
set(STDOUT_LACKS "ST_KEEP_PASS" "actual=12")
set(STDOUT_LINES 4)
set(DUMP_FILE plain.ktf)
set(DUMP_HAS "CRITERIA ST_KEEP_PASS 1 SUCCESS actual=\"\" expected=\"\" expected2=\"\" delta=\"\""
    "CRITERIA ST_KEEP_FAIL 1 FAIL actual=\"3\" expected=\"4\" expected2=\"\" delta=\"\"")
