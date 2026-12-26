function(asuka_layer name)
  qt_add_library(${name} STATIC ${ARGN})
  target_include_directories(${name} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_compile_options(${name} PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
  )
  target_compile_definitions(${name} PRIVATE QT_USE_QSTRINGBUILDER)
endfunction()

asuka_layer(asuka_domain
  domain/documents/document.cpp domain/documents/document.h
  domain/documents/documentrepository.h
  domain/documents/pdfwriter.h
  domain/documents/storageerror.h
  domain/scanning/pagefingerprint.cpp domain/scanning/pagefingerprint.h
  domain/scanning/pageimaging.h
  domain/scanning/pagelook.cpp domain/scanning/pagelook.h
  domain/scanning/pageoutline.cpp domain/scanning/pageoutline.h
  domain/scanning/pagetext.cpp domain/scanning/pagetext.h
  domain/scanning/pagetracker.cpp domain/scanning/pagetracker.h
  domain/scanning/scanarea.h
  domain/scanning/scansettings.h
  domain/scanning/textreader.h
)
target_link_libraries(asuka_domain PUBLIC Qt6::Gui)

asuka_layer(asuka_application
  application/documents/finddocument.cpp application/documents/finddocument.h
  application/documents/finishdocument.cpp application/documents/finishdocument.h
  application/documents/renamedocument.cpp application/documents/renamedocument.h
  application/scanning/scansession.cpp application/scanning/scansession.h
)
target_link_libraries(asuka_application PUBLIC asuka_domain)

asuka_layer(asuka_infra
  infra/documents/filedocumentrepository.cpp infra/documents/filedocumentrepository.h
  infra/documents/qtpdfwriter.cpp infra/documents/qtpdfwriter.h
  infra/scanning/filescansettingsrepository.cpp infra/scanning/filescansettingsrepository.h
  infra/scanning/opencvpageimaging.cpp infra/scanning/opencvpageimaging.h
  infra/scanning/tesseracttextreader.cpp infra/scanning/tesseracttextreader.h
)
target_include_directories(asuka_infra SYSTEM PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(asuka_infra PUBLIC asuka_domain PRIVATE opencv_core opencv_imgproc PkgConfig::Tesseract)

add_subdirectory(ui)

qt_add_executable(asuka main.cpp)
target_compile_definitions(asuka PRIVATE ASUKA_VERSION="${ASUKA_VERSION}")
target_link_libraries(asuka PRIVATE asuka_infra asuka_ui asuka_uiplugin)

install(TARGETS asuka
  BUNDLE DESTINATION .
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
