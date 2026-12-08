# ST-21 (REQ-021): one failure block shows the Test ID, the STEP, the CRITERIA, the values and the source location.
set(ARGS --filter ST_REPORT)
set(EXPECT_EXIT 1)
set(STDOUT_ORDER "RESULT total=1 passed=0 failed=1\n" "FAIL ST_REPORT \"실패 리포트에 위치와 값이 나온다.\"\n"
    "  STEP 2 \"계산한다.\"\n" "  CRITERIA 1 IS_EQUAL \"합이 맞다.\" at " "structure_tests.cpp:" "\n" " expected=4 actual=3\n")
