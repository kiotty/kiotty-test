# ST-25 (REQ-034): kt::viewResults keeps the tree of Test, PreCondition, Step and Criteria.
set(ARGS)
set(EXPECT_EXIT 0)
set(STDOUT_ORDER "TEST ST_TREE SUCCESS\n" "  pre_conditions\n" "    PRE 1 ST_TREE_BASE SUCCESS\n" "  steps\n" "    STEP 1 SUCCESS\n"
    "      STEP 1.1 SUCCESS\n" "    STEP 2 SUCCESS\n" "  criterias\n" "    CRITERIA 1 SUCCESS\n" "      CRITERIA 1.1 SUCCESS\n")
