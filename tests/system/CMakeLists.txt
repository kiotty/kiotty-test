# System checks: sample programs written like user code, judged from outside by run_case.cmake (ST).
# Samples see only the header (include/) and use no kt::implementation names.

function(kiotty_add_sample NAME)
    add_executable(${NAME} ${ARGN})
    target_link_libraries(${NAME} PRIVATE kiotty_test)
    set_target_properties(${NAME} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
    target_compile_options(${NAME} PRIVATE ${KIOTTY_CHECK_COMPILE_OPTIONS})
    target_link_options(${NAME} PRIVATE ${KIOTTY_CHECK_LINK_OPTIONS})
endfunction()

kiotty_add_sample(sample_app sample_app/main.cpp sample_app/structure_tests.cpp sample_app/criteria_tests.cpp sample_app/flow_tests.cpp sample_app/value_tests.cpp)
kiotty_add_sample(sample_cycle sample_cycle.cpp)
kiotty_add_sample(sample_suite64 sample_suite64.cpp)
kiotty_add_sample(sample_abort sample_abort.cpp)
kiotty_add_sample(sample_results_api sample_results_api.cpp)
kiotty_add_sample(sample_value_buffer sample_value_buffer.cpp)
kiotty_add_sample(event_dump event_dump.cpp)
if(MSVC)
    target_compile_definitions(event_dump PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# kiotty_add_system_case(<case name> <sample>): runs cases/<case name>.cmake against the sample.
function(kiotty_add_system_case CASE SAMPLE)
    add_test(NAME ${CASE}
        COMMAND ${CMAKE_COMMAND}
            -DPROGRAM=$<TARGET_FILE:${SAMPLE}>
            -DEVENT_DUMP=$<TARGET_FILE:event_dump>
            -DCASE=${CMAKE_CURRENT_SOURCE_DIR}/cases/${CASE}.cmake
            -DWORK=${CMAKE_CURRENT_BINARY_DIR}/work/${CASE}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/run_case.cmake)
endfunction()

# kiotty_add_system_build_failure(<case name> <target>): building the target must fail.
function(kiotty_add_system_build_failure CASE TARGET)
    add_test(NAME ${CASE} COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target ${TARGET})
    set_tests_properties(${CASE} PROPERTIES WILL_FAIL TRUE)
endfunction()

add_executable(non_identifier_id EXCLUDE_FROM_ALL compile/non_identifier_id.cpp)
target_link_libraries(non_identifier_id PRIVATE kiotty_test)
set_target_properties(non_identifier_id PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)

kiotty_add_system_case(ST-01-list sample_app)
kiotty_add_system_case(ST-01-run sample_app)
kiotty_add_system_build_failure(ST-01-non-identifier-id non_identifier_id)
kiotty_add_system_build_failure(ST-02-same-file duplicate_same_file)
kiotty_add_system_build_failure(ST-02-two-files duplicate_two_files)
kiotty_add_system_case(ST-03-list sample_app)
kiotty_add_system_build_failure(ST-03-five-numbers bad_depth)
kiotty_add_system_case(ST-04-flow sample_app)
kiotty_add_system_case(ST-05-fail sample_app)
kiotty_add_system_case(ST-06-list sample_app)
kiotty_add_system_case(ST-06-stop sample_app)
kiotty_add_system_case(ST-07-compare sample_app)
kiotty_add_system_case(ST-08-range sample_app)
kiotty_add_system_case(ST-09-near sample_app)
kiotty_add_system_case(ST-10-value sample_app)
kiotty_add_system_case(ST-11-environment sample_app)
kiotty_add_system_case(ST-12-end sample_app)
kiotty_add_system_case(ST-13-order sample_app)
kiotty_add_system_build_failure(ST-13-missing-id bad_id)
kiotty_add_system_case(ST-14-check sample_app)
kiotty_add_system_case(ST-15-post sample_app)
kiotty_add_system_case(ST-15-post-after-user sample_app)
kiotty_add_system_case(ST-16-suite sample_app)
kiotty_add_system_case(ST-16-limit sample_suite64)
kiotty_add_system_case(ST-17-list sample_app)
kiotty_add_system_case(ST-18-abort sample_abort)
kiotty_add_system_case(ST-19-truncate-abort sample_abort)
kiotty_add_system_case(ST-19-truncate sample_app)
kiotty_add_system_case(ST-19-split sample_app)
kiotty_add_system_case(ST-20-pass sample_app)
kiotty_add_system_case(ST-20-fail sample_app)
kiotty_add_system_case(ST-21-report sample_app)
kiotty_add_system_case(ST-25-tree sample_results_api)
kiotty_add_system_case(ST-28-bool sample_app)
kiotty_add_system_case(ST-29-cycle sample_cycle)
kiotty_add_system_case(ST-21-oid sample_app)
kiotty_add_system_case(ST-21-buffer sample_value_buffer)
kiotty_add_system_case(ST-32-keep sample_app)
kiotty_add_system_case(ST-32-plain sample_app)
kiotty_add_system_case(ST-33-enum sample_app)
kiotty_add_system_case(ST-34-hex sample_app)
kiotty_add_system_case(ST-35-folders sample_app)
kiotty_add_system_case(ST-35-blocked sample_app)
# kt::run reads argv as UTF-8, so a Korean argument only arrives intact when the Windows
# ANSI code page is UTF-8 (65001). GitHub runners use 1252, where the case cannot pass.
if(WIN32)
    execute_process(COMMAND reg query "HKLM\\SYSTEM\\CurrentControlSet\\Control\\Nls\\CodePage" /v ACP
        OUTPUT_VARIABLE KIOTTY_ACP ERROR_QUIET)
    if(KIOTTY_ACP MATCHES "65001")
        kiotty_add_system_case(ST-35-korean sample_app)
    else()
        message(STATUS "ST-35-korean skipped: the Windows ANSI code page is not UTF-8")
    endif()
endif()
