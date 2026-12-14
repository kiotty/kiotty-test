# Runs one system test case from outside the test program and judges only what a user can see:
# the exit code, standard output, standard error and the test file read by event_dump.
#
#   cmake -DPROGRAM=<exe> -DEVENT_DUMP=<exe> -DCASE=<case file> -DWORK=<directory> -P run_case.cmake
#
# A case file sets:
#   ARGS             arguments of the program
#   EXPECT_EXIT      0, 1, 2 or CRASH (any other ending)
#   DUMP_FILE        test file to read after the run (relative to WORK); DUMP_MODE: --truncate-all or --split-all
#   <S>_HAS          texts that must appear            <S> is STDOUT, STDERR or DUMP
#   <S>_LACKS        texts that must not appear
#   <S>_ORDER        texts that must appear in this order
#   <S>_COUNT        "N:text": text appears exactly N times
#   STDOUT_LINES     exact number of lines of standard output
#   SETUP_FILES      empty files to create in WORK before the run (relative paths)
# Texts are plain substrings. Line ends are LF; "\n" in a text matches a line end.
cmake_minimum_required(VERSION 3.16)

include(${CASE})
set(FAILURES "")

function(fail MESSAGE)
    set(FAILURES "${FAILURES}\n  ${MESSAGE}" PARENT_SCOPE)
endfunction()

file(REMOVE_RECURSE ${WORK})
file(MAKE_DIRECTORY ${WORK})
foreach(SETUP_FILE IN LISTS SETUP_FILES)
    file(WRITE ${WORK}/${SETUP_FILE} "")
endforeach()
execute_process(
    COMMAND ${PROGRAM} ${ARGS}
    WORKING_DIRECTORY ${WORK}
    RESULT_VARIABLE EXIT
    OUTPUT_VARIABLE STDOUT
    ERROR_VARIABLE STDERR
    ENCODING UTF8)
string(REPLACE "\r\n" "\n" STDOUT "${STDOUT}")
string(REPLACE "\r\n" "\n" STDERR "${STDERR}")

if(EXPECT_EXIT STREQUAL "CRASH")
    if(EXIT STREQUAL "0" OR EXIT STREQUAL "1" OR EXIT STREQUAL "2")
        fail("expected an abnormal end, got exit code ${EXIT}")
    endif()
elseif(NOT EXIT STREQUAL EXPECT_EXIT)
    fail("expected exit code ${EXPECT_EXIT}, got ${EXIT}")
endif()

set(DUMP "")
if(DEFINED DUMP_FILE)
    if(NOT EXISTS ${WORK}/${DUMP_FILE})
        fail("test file ${DUMP_FILE} was not written")
    else()
        execute_process(
            COMMAND ${EVENT_DUMP} ${DUMP_MODE} ${WORK}/${DUMP_FILE}
            RESULT_VARIABLE DUMP_EXIT
            OUTPUT_VARIABLE DUMP
            ERROR_VARIABLE DUMP_ERROR
            ENCODING UTF8)
        string(REPLACE "\r\n" "\n" DUMP "${DUMP}")
        if(NOT DUMP_EXIT STREQUAL "0")
            fail("event_dump failed (${DUMP_EXIT}): ${DUMP}${DUMP_ERROR}")
        endif()
    endif()
endif()

foreach(STREAM STDOUT STDERR DUMP)
    set(TEXT "${${STREAM}}")
    foreach(EXPECTED IN LISTS ${STREAM}_HAS)
        string(FIND "${TEXT}" "${EXPECTED}" POSITION)
        if(POSITION EQUAL -1)
            fail("${STREAM} lacks: ${EXPECTED}")
        endif()
    endforeach()
    foreach(UNEXPECTED IN LISTS ${STREAM}_LACKS)
        string(FIND "${TEXT}" "${UNEXPECTED}" POSITION)
        if(NOT POSITION EQUAL -1)
            fail("${STREAM} has: ${UNEXPECTED}")
        endif()
    endforeach()
    set(REST "${TEXT}")
    foreach(EXPECTED IN LISTS ${STREAM}_ORDER)
        string(FIND "${REST}" "${EXPECTED}" POSITION)
        if(POSITION EQUAL -1)
            fail("${STREAM} lacks, or has out of order: ${EXPECTED}")
            break()
        endif()
        string(LENGTH "${EXPECTED}" LENGTH)
        math(EXPR POSITION "${POSITION} + ${LENGTH}")
        string(SUBSTRING "${REST}" ${POSITION} -1 REST)
    endforeach()
    foreach(ENTRY IN LISTS ${STREAM}_COUNT)
        string(FIND "${ENTRY}" ":" COLON)
        string(SUBSTRING "${ENTRY}" 0 ${COLON} EXPECTED_COUNT)
        math(EXPR START "${COLON} + 1")
        string(SUBSTRING "${ENTRY}" ${START} -1 EXPECTED)
        set(COUNT 0)
        set(REST "${TEXT}")
        string(LENGTH "${EXPECTED}" LENGTH)
        while(TRUE)
            string(FIND "${REST}" "${EXPECTED}" POSITION)
            if(POSITION EQUAL -1)
                break()
            endif()
            math(EXPR COUNT "${COUNT} + 1")
            math(EXPR POSITION "${POSITION} + ${LENGTH}")
            string(SUBSTRING "${REST}" ${POSITION} -1 REST)
        endwhile()
        if(NOT COUNT EQUAL EXPECTED_COUNT)
            fail("${STREAM} has ${COUNT} times, expected ${EXPECTED_COUNT}: ${EXPECTED}")
        endif()
    endforeach()
endforeach()

if(DEFINED STDOUT_LINES)
    string(REGEX MATCHALL "\n" NEWLINES "${STDOUT}")
    list(LENGTH NEWLINES LINE_COUNT)
    if(NOT LINE_COUNT EQUAL STDOUT_LINES)
        fail("STDOUT has ${LINE_COUNT} lines, expected ${STDOUT_LINES}")
    endif()
endif()

if(NOT FAILURES STREQUAL "")
    message("---- exit code: ${EXIT}\n---- stdout:\n${STDOUT}\n---- stderr:\n${STDERR}\n---- test file:\n${DUMP}")
    message(FATAL_ERROR "${CASE}:${FAILURES}")
endif()
