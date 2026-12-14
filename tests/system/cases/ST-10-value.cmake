# ST-10 (REQ-010): a failed CRITERIA records its type and value texts in the report and the test file.
set(ARGS --filter ST_VALUE_* --output value.ktf)
set(EXPECT_EXIT 1)
# ST_VALUE_LONG compares two 300 byte texts that differ only in the last character (CR-012).
string(REPEAT "가나" 49 LONG_HEAD)
set(LONG_ACTUAL "\"${LONG_HEAD}abcde1\"")
set(LONG_EXPECTED "\"${LONG_HEAD}abcde2\"")
set(STDOUT_HAS "CRITERIA 1 IS_EQUAL \"같다\"" " expected=4 actual=3\n"
    "CRITERIA 1 IN_CLOSED_RANGE \"범위 안이다\"" " low=1 high=3 actual=5\n"
    "CRITERIA 1 IS_NEAR \"가깝다\"" " expected=1 delta=0.10000000000000001 actual=1.5\n"
    " expected=${LONG_EXPECTED} actual=${LONG_ACTUAL}\n")
set(DUMP_FILE value.ktf)
set(DUMP_HAS
    "CRITERIA ST_VALUE_EQUAL 1 FAIL actual=\"3\" expected=\"4\" expected2=\"\" delta=\"\""
    "CRITERIA ST_VALUE_RANGE 1 FAIL actual=\"5\" expected=\"1\" expected2=\"3\" delta=\"\""
    "CRITERIA ST_VALUE_NEAR 1 FAIL actual=\"1.5\" expected=\"1\" expected2=\"\" delta=\"0.10000000000000001\""
    "CRITERIA ST_VALUE_LONG 1 FAIL actual=\"${LONG_ACTUAL}\" expected=\"${LONG_EXPECTED}\" expected2=\"\" delta=\"\"")
