cmake_minimum_required(VERSION 3.21)
project(my-video-downloader VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    WebEngineQuick
    Sql
    Network
)

qt_standard_project_setup(REQUIRES 6.8)

set(MVD_SOURCES
    src/main.cpp
    src/core/DownloadItem.cpp
    src/core/DownloadTask.cpp
    src/core/Settings.cpp
    src/core/Database.cpp
    src/core/DownloadManager.cpp
    src/core/DownloadListModel.cpp
    src/core/DownloadItem.h
    src/core/DownloadTask.h
    src/core/Settings.h
    src/core/Database.h
    src/core/DownloadManager.h
    src/core/DownloadListModel.h
    src/core/MediaProxyModel.h
    src/core/MediaProxyModel.cpp
    src/core/FolderBrowser.h
    src/core/FolderBrowser.cpp
    src/core/SubscriptionManager.h
    src/core/SubscriptionManager.cpp
    src/youtube/YouTubeEngine.cpp
    src/youtube/YouTubeEngine.h
    src/services/ParserRegistry.cpp
    src/services/VimeoParser.cpp
    src/services/OEmbedMetadataParser.cpp
    src/services/StubParser.cpp
    src/services/ServiceParser.h
    src/services/ParserRegistry.h
    src/services/VimeoParser.h
    src/services/OEmbedMetadataParser.h
    src/services/StubParser.h
    src/services/SoundCloudParser.h
    src/services/SoundCloudParser.cpp
    src/services/BilibiliParser.h
    src/services/BilibiliParser.cpp
    src/services/TikTokParser.h
    src/services/TikTokParser.cpp
    src/media/FfmpegTask.h
    src/media/FfmpegTask.cpp
    src/media/MediaPipeline.h
    src/media/MediaPipeline.cpp
    src/AppActions.h
    src/AppActions.cpp
)

qt_add_executable(my-video-downloader ${MVD_SOURCES})

set_source_files_properties(qml/Theme/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(my-video-downloader
    URI MyVideoDownloader
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme/Theme.qml
        qml/NotificationStack.qml
        qml/components/AppCheckBox.qml
        qml/components/AppMenu.qml
        qml/components/AppMenuItem.qml
        qml/components/AppPopup.qml
        qml/components/AppProgressBar.qml
        qml/components/AppSearchBox.qml
        qml/components/AppSpinner.qml
        qml/components/AppSwitch.qml
        qml/components/AppTextField.qml
        qml/components/AboutDialog.qml
        qml/components/ConvertDialog.qml
        qml/components/DetailRow.qml
        qml/components/EmptyState.qml
        qml/components/IconButton.qml
        qml/components/MessageDialog.qml
        qml/components/PasteDialog.qml
        qml/components/PathPickerDialog.qml
        qml/components/PrimaryButton.qml
        qml/components/SecondaryButton.qml
        qml/components/TabLink.qml
        qml/views/Browser.qml
        qml/views/ControlPanel.qml
        qml/views/LicenseDialog.qml
        qml/views/MediaDetails.qml
        qml/views/MediaItemDelegate.qml
        qml/views/MediaList.qml
        qml/views/MediaListHeader.qml
        qml/views/SettingsDialog.qml
        qml/views/SubscriptionsView.qml
    RESOURCES
        resources/icons/app-icon.svg
)

target_include_directories(my-video-downloader PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")

target_link_libraries(my-video-downloader PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::WebEngineQuick
    Qt6::Sql
    Qt6::Network
)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set_target_properties(my-video-downloader PROPERTIES WIN32_EXECUTABLE OFF)
else()
    set_target_properties(my-video-downloader PROPERTIES WIN32_EXECUTABLE ON)
endif()
set_target_properties(my-video-downloader PROPERTIES MACOSX_BUNDLE ON)

# --- Windows runtime deployment (windeployqt) --------------------------------
if(WIN32)
    find_program(WINDEPLOYQT_EXECUTABLE
        NAMES windeployqt windeployqt.exe
        HINTS "${QT6_INSTALL_PREFIX}/bin" "${CMAKE_PREFIX_PATH}/bin"
        DOC "Path to windeployqt")
    if(WINDEPLOYQT_EXECUTABLE)
        set(WINDEPLOYQT_FLAGS --no-translations --qmldir "${CMAKE_SOURCE_DIR}/qml")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug")
            list(APPEND WINDEPLOYQT_FLAGS --debug)
        else()
            list(APPEND WINDEPLOYQT_FLAGS --release)
        endif()
        add_custom_target(deploy
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" ${WINDEPLOYQT_FLAGS} "$<TARGET_FILE:my-video-downloader>"
            DEPENDS my-video-downloader
            COMMENT "windeployqt: deploy Qt runtime next to the executable"
            VERBATIM)
    endif()
endif()

# --- Tests (M2+) -------------------------------------------------------------
enable_testing()

# --- Install / package -------------------------------------------------------
include(InstallRequiredSystemLibraries)
install(TARGETS my-video-downloader
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

set(CPACK_PACKAGE_NAME "My Video Downloader")
set(CPACK_PACKAGE_VENDOR "hassanxs")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
if(WIN32)
    set(CPACK_GENERATOR "WIX;ZIP")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop;TGZ")
else()
    set(CPACK_GENERATOR "DEB;RPM;TGZ")
endif()
include(CPack)
