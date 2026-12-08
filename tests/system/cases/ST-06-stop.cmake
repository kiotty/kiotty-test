# ST-06 (REQ-006): a failed CRITERIA ends the TEST; the code after it does not run.
set(ARGS --filter ST_CRITERIA_STOP)
set(EXPECT_EXIT 1)
set(STDOUT_HAS "FAIL ST_CRITERIA_STOP ")
set(STDERR_LACKS "AFTER_CRITERIA")
