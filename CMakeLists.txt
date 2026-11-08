cmake_minimum_required(VERSION 3.16)
project(Calculator VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTORCC ON)

# ซอร์สโค้ดเป็น UTF-8 (มีตัวอักษรไทยและตัวยก) MSVC ต้องบอกให้ชัด
if(MSVC)
    add_compile_options(/utf-8)
endif()

# ---- ชุดทดสอบตรรกะ (ไม่ต้องใช้ Qt)
enable_testing()
add_executable(test_engine test_engine.cpp calc_engine.hpp)
add_test(NAME engine COMMAND test_engine)

# ---- โปรแกรมหลัก (Qt 6 ถ้ามี ไม่งั้นใช้ Qt 5)
find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets)
if(NOT QT_VERSION_MAJOR)
    message(WARNING "ไม่พบ Qt จึง build เฉพาะชุดทดสอบ (ดู README.md วิธีติดตั้ง Qt)")
    return()
endif()
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(APP_SOURCES main.cpp calc_engine.hpp resources.qrc)

if(APPLE)
    set(APP_ICON ${CMAKE_CURRENT_SOURCE_DIR}/icons/icon.icns)
    set_source_files_properties(${APP_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    list(APPEND APP_SOURCES ${APP_ICON})
endif()

if(WIN32)
    # ไอคอนของไฟล์ calculator.exe ใน Explorer
    enable_language(RC)
    list(APPEND APP_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/icons/calculator.rc)
endif()

if(ANDROID AND QT_VERSION_MAJOR EQUAL 6)
    # Android ต้องสร้างด้วย qt_add_executable (ได้ไลบรารี .so แล้วแพ็กเป็น APK)
    qt_add_executable(calculator ${APP_SOURCES})
else()
    add_executable(calculator WIN32 MACOSX_BUNDLE ${APP_SOURCES})
endif()
target_link_libraries(calculator PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(ANDROID)
    set_target_properties(calculator PROPERTIES
        QT_ANDROID_APP_NAME "Calculator"
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
        QT_ANDROID_VERSION_CODE 1)
    # โฟลเดอร์ที่มี AndroidManifest.xml + res/ (ไอคอนแอป) ส่งเข้ามาจาก workflow
    if(ANDROID_PACKAGE_DIR)
        set_target_properties(calculator PROPERTIES
            QT_ANDROID_PACKAGE_SOURCE_DIR "${ANDROID_PACKAGE_DIR}")
    endif()
endif()

if(APPLE)
    set_target_properties(calculator PROPERTIES
        OUTPUT_NAME "Calculator"
        MACOSX_BUNDLE_BUNDLE_NAME "Calculator"
        MACOSX_BUNDLE_ICON_FILE "icon.icns"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.example.calculator"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}")
endif()

# ---- ติดตั้งบน Linux (sudo cmake --install build): โปรแกรม + ไอคอน + เมนูแอป
include(GNUInstallDirs)
if(NOT APPLE AND NOT ANDROID)
    install(TARGETS calculator RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    install(FILES packaging/calculator.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    foreach(size 16 32 64 128 256 512)
        install(FILES icons/icon-${size}.png
                DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/${size}x${size}/apps
                RENAME calculator.png)
    endforeach()
endif()
