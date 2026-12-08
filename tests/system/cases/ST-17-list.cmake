# ST-17 (REQ-017): the list shows the STEPs and CRITERIAs of both branches without running the body.
set(ARGS --list)
set(EXPECT_EXIT 0)
set(STDOUT_ORDER "TEST ST_BRANCH " "  STEP 1 \"참 분기\"\n" "  STEP 2 \"거짓 분기\"\n" "  CRITERIA 1 IS_TRUE \"참 분기의 조건\"\n"
    "  CRITERIA 2 IS_FALSE \"거짓 분기의 조건\"\n")
set(STDERR_LACKS "BODY_RAN")
