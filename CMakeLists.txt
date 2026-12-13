cmake_minimum_required(VERSION 3.16)

project(pkitool VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets LinguistTools)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets LinguistTools)
find_package(Iconv REQUIRED)
find_package(GTest CONFIG REQUIRED)

enable_testing()

set(TS_FILES
  pkitool_zh_CN.ts
  pkitool_en_US.ts
)

set(PROJECT_SOURCES
  main.cpp
  mainwindow.cpp
  mainwindow.h
  zoomabletextedit.cpp
  zoomabletextedit.h
  tool.cpp
  tool.h
  res.qrc
  com_enum.h
  charpage.cpp
  charpage.h
  ${TS_FILES}
)

set(TEST_SOURCES
  tool.cpp
  tool.h
  tst_test.cpp
)

# -------------------- 主程序 --------------------
if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(pkitool
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        tool.h tool.cpp
        errnum.h
    )
    qt_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
else()
    if(ANDROID)
        add_library(pkitool SHARED
            ${PROJECT_SOURCES}
        )
    else()
        add_executable(pkitool
            ${PROJECT_SOURCES}
        )
    endif()
    qt5_create_translation(QM_FILES ${CMAKE_SOURCE_DIR} ${TS_FILES})
endif()

target_link_libraries(pkitool PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Iconv::Iconv
)

# -------------------- 单元测试 --------------------
add_executable(pkitool_test
  ${TEST_SOURCES}
)

target_link_libraries(pkitool_test PRIVATE
  Qt${QT_VERSION_MAJOR}::Widgets
  GTest::gmock
  GTest::gtest_main
  Iconv::Iconv
)

add_test(NAME pkitool_test COMMAND pkitool_test)

# -------------------- 打包相关 --------------------
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.pkitool)
endif()

set_target_properties(pkitool PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS pkitool
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(pkitool)
endif()
