set(screens
  DocumentScreen
  LibraryScreen
  Main
  ScanArea
  ScanScreen
  SettingsScreen
)
foreach(screen IN LISTS screens)
  set_source_files_properties(qml/${screen}.qml PROPERTIES QT_RESOURCE_ALIAS ${screen}.qml)
  list(APPEND qml_files qml/${screen}.qml)
endforeach()

qt_add_qml_module(asuka_ui
  STATIC
  OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/qml/Asuka
  URI Asuka
  QML_FILES ${qml_files}
  SOURCES
    imageview.cpp imageview.h
    librarymodel.cpp librarymodel.h
    scanner.cpp scanner.h
    settings.cpp settings.h
)
target_include_directories(asuka_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/.. PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(asuka_ui PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
)
target_link_libraries(asuka_ui PUBLIC asuka_application Qt6::Concurrent Qt6::Multimedia Qt6::Quick)

qt_add_translations(asuka_ui
  TS_FILES ${PROJECT_SOURCE_DIR}/translations/asuka_pt.ts
  RESOURCE_PREFIX /i18n
)
