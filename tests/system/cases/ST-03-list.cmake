# ST-03 (REQ-003): STEP numbers of depth 1 to 4 appear as written.
set(ARGS --list)
set(EXPECT_EXIT 0)
set(STDOUT_ORDER "TEST ST_STEP_DEPTH " "  STEP 1 \"첫 단계\"\n" "  STEP 2.1 \"둘째 깊이\"\n" "  STEP 2.1.2 \"셋째 깊이\"\n"
    "  STEP 2.1.2.3 \"넷째 깊이\"\n")
