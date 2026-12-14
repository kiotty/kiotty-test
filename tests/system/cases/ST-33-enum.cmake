# ST-33 (REQ-057): an enum with kt_enum_name is recorded as name(number); without a name, as a number.
set(ARGS --filter ST_ENUM_* --output enum.ktf)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "RESULT total=3 passed=0 failed=3\n" " expected=BLUE(2) actual=RED(1)\n" " expected=2 actual=1\n"
    " expected=RED(1) actual=3\n")
set(DUMP_FILE enum.ktf)
set(DUMP_HAS "CRITERIA ST_ENUM_NAMED 1 FAIL actual=\"RED(1)\" expected=\"BLUE(2)\""
    "CRITERIA ST_ENUM_PLAIN 1 FAIL actual=\"1\" expected=\"2\""
    "CRITERIA ST_ENUM_UNNAMED 1 FAIL actual=\"3\" expected=\"RED(1)\"")
