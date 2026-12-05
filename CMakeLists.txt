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
    src/capture/DxgiCapture.cpp
    src/capture/DxgiCapture.h
    src/core/RecordingController.cpp
    src/core/RecordingController.h
    src/core/RecordingSession.cpp
    src/core/RecordingSession.h
    src/core/EncoderWorker.cpp
    src/core/EncoderWorker.h
    src/encoder/VideoEncoder.cpp
    src/encoder/VideoEncoder.h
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

    target_link_libraries(LiteCapture PRIVATE
        mfplat
        mfreadwrite
        mfuuid
        ole32
        d3d11
        dxgi
    )
endif()





add_executable(EncoderTest
    tests/encoder_test.cpp
    src/encoder/VideoEncoder.cpp
    src/encoder/VideoEncoder.h
)

target_include_directories(EncoderTest PRIVATE
    src/encoder
)

target_link_libraries(EncoderTest PRIVATE
    Qt6::Widgets
)

if(WIN32)
    target_compile_definitions(EncoderTest PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )

    target_link_libraries(EncoderTest PRIVATE
        mfplat
        mfreadwrite
        mfuuid
        ole32
        d3d11
        dxgi
    )
endif()
