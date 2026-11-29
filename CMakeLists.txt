cmake_minimum_required(VERSION 3.21)

project(FlashPrint
    VERSION 0.3.0
    DESCRIPTION "Fast, beautiful screenshots for Linux, Windows and macOS"
    HOMEPAGE_URL "https://github.com/Frraz/flash-print"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(MSVC)
    add_compile_options(/utf-8) # sources contain non-ASCII text (language names, typography)
endif()

option(FLASHPRINT_BUILD_TESTS "Build unit tests" ON)
option(FLASHPRINT_REQUIRE_TRANSLATIONS "Fail if Qt LinguistTools is missing (release builds)" OFF)

find_package(Qt6 6.9 REQUIRED COMPONENTS Core Gui Widgets Network Quick QuickControls2)
find_package(Qt6 QUIET COMPONENTS LinguistTools)
if(UNIX AND NOT APPLE)
    find_package(Qt6 REQUIRED COMPONENTS DBus)
endif()

qt_standard_project_setup(REQUIRES 6.9)

# ---------------------------------------------------------------------------
# Core: pure rendering / geometry logic, no QtQuick (unit-testable)
# ---------------------------------------------------------------------------
add_library(flashprint_core STATIC
    src/core/Annotation.h src/core/Annotation.cpp
    src/core/Selection.h  src/core/Selection.cpp
    src/core/Render.h     src/core/Render.cpp
    src/core/FileNames.h
    src/core/Accelerator.h
    src/core/InstallKind.h
)
target_include_directories(flashprint_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(flashprint_core PUBLIC Qt6::Gui)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
qt_add_executable(flashprint WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/app/Application.h    src/app/Application.cpp
    src/app/SingleInstance.h src/app/SingleInstance.cpp
    src/app/GnomeShortcut.h  src/app/GnomeShortcut.cpp
    src/app/AppIcon.h        src/app/AppIcon.cpp
    src/app/DemoRender.h     src/app/DemoRender.cpp
    src/capture/ScreenCapture.h src/capture/ScreenCapture.cpp
    src/capture/WindowList.h    src/capture/WindowList.cpp
    src/app/Translator.h     src/app/Translator.cpp
    src/app/Uninstaller.h    src/app/Uninstaller.cpp
    src/hotkey/NativeHotkeys.h src/hotkey/NativeHotkeys.cpp
)

if(WIN32)
    target_sources(flashprint PRIVATE packaging/windows/flashprint.rc)
elseif(APPLE)
    set(FLASHPRINT_ICNS ${CMAKE_CURRENT_SOURCE_DIR}/resources/icons/flashprint.icns)
    target_sources(flashprint PRIVATE ${FLASHPRINT_ICNS})
    set_source_files_properties(${FLASHPRINT_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_link_libraries(flashprint PRIVATE "-framework Carbon" "-framework CoreGraphics")
endif()

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(flashprint
    URI FlashPrint
    VERSION 1.0
    QML_FILES
        qml/Overlay.qml
        qml/Toolbar.qml
        qml/Panel.qml
        qml/IconButton.qml
        qml/PillButton.qml
        qml/Icon.qml
        qml/Divider.qml
        qml/ColorSwatch.qml
        qml/Tip.qml
        qml/Theme.qml
        qml/Icons.js
        qml/ValuePopover.qml
        qml/ToolOptionsPopover.qml
        qml/OptionRow.qml
        qml/Segmented.qml
        qml/Toggle.qml
        qml/FpSlider.qml
        qml/CaptureToast.qml
        qml/SettingsWindow.qml
        qml/SettingsSection.qml
        qml/SettingsRow.qml
        qml/ShortcutRecorder.qml
        qml/PermissionPrompt.qml
    SOURCES
        src/editor/EditorItem.h src/editor/EditorItem.cpp
        src/app/Settings.h src/app/Settings.cpp
)

target_compile_definitions(flashprint PRIVATE FP_VERSION="${PROJECT_VERSION}")
# qmltyperegistrar includes QML_ELEMENT headers by file name
target_include_directories(flashprint PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR}/src/editor ${CMAKE_CURRENT_SOURCE_DIR}/src/app)
target_link_libraries(flashprint PRIVATE flashprint_core Qt6::Widgets Qt6::Network Qt6::Quick Qt6::QuickControls2)

if(UNIX AND NOT APPLE)
    target_link_libraries(flashprint PRIVATE Qt6::DBus)
    target_compile_definitions(flashprint PRIVATE FP_HAVE_DBUS)
    # X11: snap the selection to windows under the cursor
    find_library(XCB_LIBRARY xcb)
    find_path(XCB_INCLUDE_DIR xcb/xcb.h)
    if(XCB_LIBRARY AND XCB_INCLUDE_DIR)
        target_link_libraries(flashprint PRIVATE ${XCB_LIBRARY})
        target_include_directories(flashprint PRIVATE ${XCB_INCLUDE_DIR})
        target_compile_definitions(flashprint PRIVATE FP_HAVE_XCB)
    endif()
endif()

# ---------------------------------------------------------------------------
# Translations (embedded as :/i18n/flashprint_<lang>.qm)
# ---------------------------------------------------------------------------
set(FLASHPRINT_LANGUAGES en pt_BR es fr de it ru zh_CN ja ko)
if(Qt6LinguistTools_FOUND)
    set(FLASHPRINT_TS_FILES "")
    foreach(fp_lang IN LISTS FLASHPRINT_LANGUAGES)
        list(APPEND FLASHPRINT_TS_FILES i18n/flashprint_${fp_lang}.ts)
    endforeach()
    # IMMEDIATE_CALL: the deferred variant breaks when the project path contains spaces.
    qt_add_translations(flashprint
        IMMEDIATE_CALL
        SOURCE_TARGETS flashprint
        TS_FILES ${FLASHPRINT_TS_FILES}
        RESOURCE_PREFIX /i18n
        LUPDATE_OPTIONS -no-obsolete -locations none)
elseif(FLASHPRINT_REQUIRE_TRANSLATIONS)
    message(FATAL_ERROR "Qt LinguistTools is required to build translations")
else()
    message(WARNING "Qt LinguistTools not found: building without translations "
                    "(install qt6-l10n-tools and qt6-tools-dev)")
endif()

set_target_properties(flashprint PROPERTIES
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/Info.plist.in
    MACOSX_BUNDLE_BUNDLE_NAME "Flash Print"
    MACOSX_BUNDLE_ICON_FILE flashprint.icns
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.flashprint.FlashPrint
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
)

include(GNUInstallDirs)
install(TARGETS flashprint
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(UNIX AND NOT APPLE)
    install(FILES resources/io.github.flashprint.FlashPrint.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(FILES resources/io.github.flashprint.FlashPrint.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
    install(FILES resources/io.github.flashprint.FlashPrint.metainfo.xml
        DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
endif()

# ---------------------------------------------------------------------------
# Packaging: `cpack -G DEB` from the build directory
# ---------------------------------------------------------------------------
set(CPACK_PACKAGE_NAME flashprint)
set(CPACK_PACKAGE_VENDOR "Flash Print contributors")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "${PROJECT_DESCRIPTION}")
set(CPACK_PACKAGE_HOMEPAGE_URL "${PROJECT_HOMEPAGE_URL}")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Flash Print contributors")
set(CPACK_DEBIAN_PACKAGE_SECTION graphics)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qml6-module-qtquick, qml6-module-qtquick-shapes, qml6-module-qtquick-effects, qml6-module-qtquick-controls, qml6-module-qtquick-templates, qml6-module-qtquick-layouts, qml6-module-qtquick-dialogs, qml6-module-qtquick-window, qml6-module-qtqml-workerscript, qt6-wayland")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
include(CPack)

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(FLASHPRINT_BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    enable_testing()
    qt_add_executable(tst_core tests/tst_core.cpp)
    target_link_libraries(tst_core PRIVATE flashprint_core Qt6::Test)
    add_test(NAME tst_core COMMAND tst_core)
    set_tests_properties(tst_core PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
