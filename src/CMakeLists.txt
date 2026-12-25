qt_add_executable(asuka main.cpp)

set_source_files_properties(qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
qt_add_qml_module(asuka
  URI Asuka
  QML_FILES qml/Main.qml
)

target_compile_definitions(asuka PRIVATE ASUKA_VERSION="${ASUKA_VERSION}")
target_compile_options(asuka PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
)
target_link_libraries(asuka PRIVATE Qt6::Quick)

install(TARGETS asuka
  BUNDLE DESTINATION .
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
