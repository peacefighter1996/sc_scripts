add_executable(test_local_hasher test_local_hasher.cpp)
target_include_directories(test_local_hasher PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)
target_link_libraries(test_local_hasher PRIVATE scout_core_lib)
add_test(NAME local_hasher_tests COMMAND test_local_hasher)

add_executable(test_time_conversion test_time_conversion.cpp)
target_include_directories(test_time_conversion PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)
target_link_libraries(test_time_conversion PRIVATE scout_core_lib)
add_test(NAME time_conversion_tests COMMAND test_time_conversion)

enable_testing()

# Minimal test executable that links the project core library. Avoid external test frameworks to keep
# bootstrapping simple and robust on dev machines.
add_executable(unit_tests test_point_store.cpp)
target_include_directories(unit_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src)
target_link_libraries(unit_tests PRIVATE scout_core_lib)

add_test(NAME UnitTests COMMAND unit_tests)

if(SCOUT_BUILD_APP)
	add_test(NAME crash_report_tests
		COMMAND ${CMAKE_COMMAND}
			"-DENGINE=$<TARGET_FILE:scout_engine>"
			"-DTEST_DIR=${CMAKE_CURRENT_BINARY_DIR}/crash_report_test_$<CONFIG>"
			-P "${CMAKE_CURRENT_SOURCE_DIR}/test_crash_report.cmake")
endif()
