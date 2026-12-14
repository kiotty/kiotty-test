# ST-21 (REQ-021): values that differ only in the last character are reported in full (CR-012).
set(ARGS --filter ST_REPORT_OID)
set(EXPECT_EXIT 1)
set(STDOUT_HAS
    " expected=\"1.2.410.200001.1.11801.20261214.123456.789.2\" actual=\"1.2.410.200001.1.11801.20261214.123456.789.1\"\n")
