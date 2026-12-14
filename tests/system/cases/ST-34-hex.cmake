# ST-34 (REQ-058): only values wrapped with kt::hex are recorded in hexadecimal, and the judgement does not change.
set(ARGS --filter ST_HEX_* --output hex.ktf)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=4 passed=1 failed=3\n" " expected=32 actual=0x10\n" " expected=1 actual=0xffffffff\n"
    " expected=BLUE(2) actual=RED(0x1)\n")
set(STDOUT_LACKS "FAIL ST_HEX_SAME")
set(DUMP_FILE hex.ktf)
set(DUMP_HAS "CRITERIA ST_HEX_TAG 1 FAIL actual=\"0x10\" expected=\"32\""
    "CRITERIA ST_HEX_NEGATIVE 1 FAIL actual=\"0xffffffff\" expected=\"1\""
    "CRITERIA ST_HEX_ENUM 1 FAIL actual=\"RED(0x1)\" expected=\"BLUE(2)\"")
