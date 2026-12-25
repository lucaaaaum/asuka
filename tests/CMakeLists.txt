find_package(Qt6 6.8 REQUIRED COMPONENTS QuickTest)

qt_add_executable(qml_tests main.cpp)
target_link_libraries(qml_tests PRIVATE Qt6::QuickTest)
target_compile_definitions(qml_tests PRIVATE
  QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)
add_test(NAME qml_tests COMMAND qml_tests)
