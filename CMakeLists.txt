cmake_minimum_required(VERSION 3.21)

project(AnyConvert LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(AnyConvert WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/ScanWorker.cpp
    src/ScanWorker.h
    src/HcFrameScanner.cpp
    src/HcFrameScanner.h
    src/HcProtocolParseAsc.cpp
    src/HcProtocolParseAsc.h
)

target_link_libraries(AnyConvert PRIVATE Qt6::Widgets)

include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Core)

    add_executable(scanner_tests
        tests/ScannerTests.cpp
        src/HcFrameScanner.cpp
        src/HcFrameScanner.h
        src/HcProtocolParseAsc.cpp
        src/HcProtocolParseAsc.h
    )
    target_include_directories(scanner_tests PRIVATE src)
    target_link_libraries(scanner_tests PRIVATE Qt6::Core)
    add_test(NAME scanner_tests COMMAND scanner_tests)
endif()
