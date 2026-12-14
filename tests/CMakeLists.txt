add_executable(lexer_test test_lexer.cpp)
target_link_libraries(lexer_test PRIVATE gibc_core nlohmann_json::nlohmann_json)
add_test(NAME lexer COMMAND lexer_test "${CMAKE_CURRENT_SOURCE_DIR}/lexer_cases.json")

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME cli COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_cli.py" "$<TARGET_FILE:gibc>")
endif()
