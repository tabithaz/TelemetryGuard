cmake_minimum_required(VERSION 3.16)
project(TelemetryGuard VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

add_executable(telemetry_guard src/main.cpp)
target_compile_definitions(telemetry_guard PRIVATE
    TELEMETRY_GUARD_VERSION="${PROJECT_VERSION}")

include(GNUInstallDirs)
install(TARGETS telemetry_guard
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES README.md
    DESTINATION ${CMAKE_INSTALL_DOCDIR})

set(CPACK_PACKAGE_NAME "TelemetryGuard")
set(CPACK_PACKAGE_VENDOR "tabithaz")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "C++ telemetry health and release-gate diagnostics")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/README.md")
set(CPACK_GENERATOR "TGZ;ZIP")
include(CPack)
if(BUILD_TESTING)
add_executable(limit_margin_test tests/limit_margin_test.cpp)
add_executable(rate_of_change_test tests/rate_of_change_test.cpp)
add_executable(sequence_integrity_test tests/sequence_integrity_test.cpp)
add_executable(freshness_test tests/freshness_test.cpp)
add_executable(jitter_test tests/jitter_test.cpp)
add_executable(dropout_test tests/dropout_test.cpp)
add_executable(saturation_test tests/saturation_test.cpp)
add_executable(sensor_agreement_test tests/sensor_agreement_test.cpp)
add_executable(frozen_signal_test tests/frozen_signal_test.cpp)
add_executable(sensor_drift_test tests/sensor_drift_test.cpp)
add_executable(spike_detection_test tests/spike_detection_test.cpp)
add_executable(quantization_test tests/quantization_test.cpp)
add_executable(checksum_integrity_test tests/checksum_integrity_test.cpp)
add_executable(noise_floor_test tests/noise_floor_test.cpp)
add_executable(timestamp_monotonicity_test tests/timestamp_monotonicity_test.cpp)
add_executable(gap_timing_test tests/gap_timing_test.cpp)
add_executable(outlier_run_test tests/outlier_run_test.cpp)
add_executable(bias_shift_test tests/bias_shift_test.cpp)
add_executable(variance_shift_test tests/variance_shift_test.cpp)
add_executable(range_utilization_test tests/range_utilization_test.cpp)
add_executable(slew_rate_test tests/slew_rate_test.cpp)
add_executable(deadband_test tests/deadband_test.cpp)
add_executable(step_change_test tests/step_change_test.cpp)
add_executable(timestamp_drift_test tests/timestamp_drift_test.cpp)
add_executable(oscillation_test tests/oscillation_test.cpp)
add_executable(signal_flatline_test tests/signal_flatline_test.cpp)
add_executable(stuck_bit_test tests/stuck_bit_test.cpp)
add_executable(counter_regression_test tests/counter_regression_test.cpp)

endif()

set(telemetry_targets
    telemetry_guard limit_margin_test rate_of_change_test sequence_integrity_test
    freshness_test jitter_test dropout_test saturation_test sensor_agreement_test
    frozen_signal_test sensor_drift_test spike_detection_test quantization_test
    checksum_integrity_test noise_floor_test timestamp_monotonicity_test gap_timing_test
    outlier_run_test bias_shift_test variance_shift_test range_utilization_test
    slew_rate_test deadband_test step_change_test timestamp_drift_test oscillation_test
    signal_flatline_test stuck_bit_test counter_regression_test
)

foreach(target ${telemetry_targets})
    if(TARGET ${target})
        target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
        target_compile_options(${target} PRIVATE
            $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic -UNDEBUG>
        )
    endif()
endforeach()

if(BUILD_TESTING)
enable_testing()
add_test(
    NAME synthetic_health_check
    COMMAND ${CMAKE_COMMAND}
        -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/synthetic_health_check.cmake
)
add_test(NAME csv_playback COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DCSV_FILE=${CMAKE_CURRENT_SOURCE_DIR}/examples/readings.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/csv_playback.cmake)
add_test(NAME csv_channel_identity COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/csv_channel_identity.cmake)
add_test(NAME control_character_rejection COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/control_character_rejection.cmake)
add_test(NAME input_channel_limit COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/input_channel_limit.cmake)
add_test(NAME input_row_limit COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/input_row_limit.cmake)
add_test(NAME quoted_csv_fields COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/quoted_csv_fields.cmake)
add_test(NAME baseline_comparison COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/baseline_comparison.cmake)
add_test(NAME integrated_limit_margins COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DCSV_FILE=${CMAKE_CURRENT_SOURCE_DIR}/examples/readings.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/integrated_limit_margins.cmake)
add_test(NAME transition_events COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/transition_events.cmake)
add_test(NAME predictive_margin_events COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/predictive_margin_events.cmake)
add_test(NAME stdin_playback COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DCSV_FILE=${CMAKE_CURRENT_SOURCE_DIR}/examples/readings.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/stdin_playback.cmake)
add_test(NAME exit_policy COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/exit_policy.cmake)
add_test(NAME health_score_gate COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/health_score_gate.cmake)
add_test(NAME availability_gate COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/availability_gate.cmake)
add_test(NAME channel_count_gate COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/channel_count_gate.cmake)
add_test(NAME required_channel_gate COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/required_channel_gate.cmake)
add_test(NAME required_channels_manifest COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DCSV_FILE=${CMAKE_CURRENT_SOURCE_DIR}/examples/readings.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/required_channels_manifest.cmake)
add_test(NAME policy_file COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DCSV_FILE=${CMAKE_CURRENT_SOURCE_DIR}/examples/readings.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/policy_file.cmake)
add_test(NAME policy_validation COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/policy_validation.cmake)
add_test(NAME config_input_limits COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DCSV_FILE=${CMAKE_CURRENT_SOURCE_DIR}/examples/readings.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/config_input_limits.cmake)
add_test(NAME install_layout COMMAND ${CMAKE_COMMAND}
    -DBUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DEXPECTED_VERSION=${PROJECT_VERSION}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/install_layout.cmake)
add_test(NAME regression_gate COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/regression_gate.cmake)
add_test(NAME diagnostic_reasons COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/diagnostic_reasons.cmake)
add_test(NAME json_output COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DCSV_FILE=${CMAKE_CURRENT_SOURCE_DIR}/examples/readings.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/json_output.cmake)
add_test(NAME ndjson_output COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DCSV_FILE=${CMAKE_CURRENT_SOURCE_DIR}/examples/readings.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/ndjson_output.cmake)
add_test(NAME prometheus_output COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DCSV_FILE=${CMAKE_CURRENT_SOURCE_DIR}/examples/readings.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/prometheus_output.cmake)
add_test(NAME junit_output COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/junit_output.cmake)
add_test(NAME github_annotations COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/github_annotations.cmake)
add_test(NAME html_output COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/html_output.cmake)
add_test(NAME sarif_output COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DEXPECTED_VERSION=${PROJECT_VERSION}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/sarif_output.cmake)
add_test(NAME output_file COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/output_file.cmake)
add_test(NAME output_path_conflicts COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/output_path_conflicts.cmake)
add_test(NAME input_validation COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/input_validation.cmake)
add_test(NAME cli_help COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_help.cmake)
add_test(NAME csv_report COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/csv_report.cmake)
add_test(NAME series_monitor COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -DDEMO_SERIES=${CMAKE_CURRENT_SOURCE_DIR}/examples/demo-series.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/series_monitor.cmake)
add_test(NAME utf8_input COMMAND ${CMAKE_COMMAND}
    -DTELEMETRY_GUARD=$<TARGET_FILE:telemetry_guard>
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/utf8_input.cmake)
add_test(NAME limit_margin_analysis COMMAND limit_margin_test)
add_test(NAME rate_of_change_analysis COMMAND rate_of_change_test)
add_test(NAME sequence_integrity_analysis COMMAND sequence_integrity_test)
add_test(NAME freshness_analysis COMMAND freshness_test)
add_test(NAME jitter_analysis COMMAND jitter_test)
add_test(NAME dropout_analysis COMMAND dropout_test)
add_test(NAME saturation_analysis COMMAND saturation_test)
add_test(NAME sensor_agreement_analysis COMMAND sensor_agreement_test)
add_test(NAME frozen_signal_analysis COMMAND frozen_signal_test)
add_test(NAME sensor_drift_analysis COMMAND sensor_drift_test)
add_test(NAME spike_detection_analysis COMMAND spike_detection_test)
add_test(NAME quantization_analysis COMMAND quantization_test)
add_test(NAME checksum_integrity_analysis COMMAND checksum_integrity_test)
add_test(NAME noise_floor_analysis COMMAND noise_floor_test)
add_test(NAME timestamp_monotonicity_analysis COMMAND timestamp_monotonicity_test)
add_test(NAME gap_timing_analysis COMMAND gap_timing_test)
add_test(NAME outlier_run_analysis COMMAND outlier_run_test)
add_test(NAME bias_shift_analysis COMMAND bias_shift_test)
add_test(NAME variance_shift_analysis COMMAND variance_shift_test)
add_test(NAME range_utilization_analysis COMMAND range_utilization_test)
add_test(NAME slew_rate_analysis COMMAND slew_rate_test)
add_test(NAME deadband_analysis COMMAND deadband_test)
add_test(NAME step_change_analysis COMMAND step_change_test)
add_test(NAME timestamp_drift_analysis COMMAND timestamp_drift_test)
add_test(NAME oscillation_analysis COMMAND oscillation_test)
add_test(NAME signal_flatline_analysis COMMAND signal_flatline_test)
add_test(NAME stuck_bit_analysis COMMAND stuck_bit_test)
add_test(NAME counter_regression_analysis COMMAND counter_regression_test)
endif()
