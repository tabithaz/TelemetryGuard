set(header "channel,value,warning_min,warning_max,critical_min,critical_max,unit,age_seconds,warning_age_seconds,max_age_seconds")
set(csv "${CMAKE_CURRENT_BINARY_DIR}/utf8_input.csv")
# A valid multi-byte unit must survive report serialization unchanged.
file(WRITE "${csv}" "${header}\nTempérature,70,-40,85,-55,100,°C,1,4,5\n")
execute_process(COMMAND "${TELEMETRY_GUARD}" --csv "${csv}" --json --fail-on never
                RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0 OR NOT output MATCHES "Température" OR NOT output MATCHES "°C")
    message(FATAL_ERROR "Valid UTF-8 was not preserved: ${result} ${output} ${error}")
endif()
# Standalone continuation byte, overlong encoding, surrogate and truncated code point.
string(ASCII 128 invalid_continuation)
string(ASCII 192 175 invalid_overlong)
string(ASCII 237 160 128 invalid_surrogate)
string(ASCII 240 159 invalid_truncated)
foreach(invalid IN ITEMS "${invalid_continuation}" "${invalid_overlong}" "${invalid_surrogate}" "${invalid_truncated}")
    file(WRITE "${csv}" "${header}\nChannel${invalid},70,-40,85,-55,100,C,1,4,5\n")
    execute_process(COMMAND "${TELEMETRY_GUARD}" --csv "${csv}" --json
                    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT result EQUAL 3 OR NOT output STREQUAL "" OR NOT error MATCHES "valid UTF-8")
        message(FATAL_ERROR "Malformed UTF-8 was not rejected atomically: ${result} ${error}")
    endif()
endforeach()
file(WRITE "${csv}" "${header}\nChannel,70,-40,85,-55,100,   ,1,4,5\n")
execute_process(COMMAND "${TELEMETRY_GUARD}" --csv "${csv}" --json
                RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 3 OR NOT output STREQUAL "" OR NOT error MATCHES "unit cannot be blank")
    message(FATAL_ERROR "Blank unit was not rejected: ${result} ${error}")
endif()
