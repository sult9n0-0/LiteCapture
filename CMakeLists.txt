cmake_minimum_required(VERSION 3.25)

project(LiteCapture
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(LiteCapture
    src/main.cpp
    src/Panel.cpp
    src/PreviewPanel.cpp
    src/capture/ScreenCapture.cpp
)

target_link_libraries(LiteCapture
    PRIVATE Qt6::Widgets
)

if(WIN32)
    target_compile_definitions(LiteCapture PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
endif()



