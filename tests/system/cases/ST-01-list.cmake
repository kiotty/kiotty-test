# ST-01 (REQ-001): TESTs defined with ID and summary appear in the list.
set(ARGS --list)
set(EXPECT_EXIT 0)
set(STDOUT_HAS "TEST ST_ID_A \"첫째\"\n" "TEST ST_ID_B \"둘째\"\n")
