cmake_minimum_required(VERSION 3.21)
project(my-video-downloader VERSION 0.2.0 LANGUAGES CXX)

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
    src/core/FfmpegProvisioner.h
    src/core/FfmpegProvisioner.cpp
    src/core/YtdlpProvisioner.h
    src/core/YtdlpProvisioner.cpp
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
    src/services/RumbleParser.h
    src/services/RumbleParser.cpp
    src/services/AdultSiteParser.h
    src/services/AdultSiteParser.cpp
    src/services/TwitchParser.h
    src/services/TwitchParser.cpp
    src/services/BitchuteParser.h
    src/services/BitchuteParser.cpp
    src/services/PageMediaParser.h
    src/services/PageMediaParser.cpp
    src/services/RaiParser.h
    src/services/RaiParser.cpp
    src/services/TwitterParser.h
    src/services/TwitterParser.cpp
    src/services/YtdlpParser.h
    src/services/YtdlpParser.cpp
    src/media/FfmpegTask.h
    src/media/FfmpegTask.cpp
    src/media/MediaPipeline.h
    src/media/MediaPipeline.cpp
    src/AppActions.h
    src/AppActions.cpp
)

if(WIN32)
    configure_file(src/app-icon.rc.in "${CMAKE_BINARY_DIR}/app-icon.rc" @ONLY)
    list(APPEND MVD_SOURCES "${CMAKE_BINARY_DIR}/app-icon.rc")
endif()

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
        qml/components/FfmpegDialog.qml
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
        resources/icons/preferences.svg
        resources/icons/control-panel.svg
        resources/icons/filter.svg
        resources/icons/sort.svg
        resources/icons/more.svg
        resources/icons/home.svg
        resources/icons/back.svg
        resources/icons/forward.svg
        resources/icons/refresh.svg
        resources/icons/browser.svg
        resources/icons/browser-white.svg
        resources/icons/folder.svg
        resources/icons/file.svg
        i18n/i18n.qrc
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

        # Staged deployment consumed by CPack (the MSI must bundle the runtime).
        add_custom_target(deploy-stage
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" ${WINDEPLOYQT_FLAGS}
                    --dir "${CMAKE_BINARY_DIR}/deploy"
                    "$<TARGET_FILE:my-video-downloader>"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "$<TARGET_FILE:my-video-downloader>"
                    "${CMAKE_BINARY_DIR}/deploy/"
            DEPENDS my-video-downloader
            COMMENT "windeployqt: stage Qt runtime for packaging"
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

if(WIN32)
    # Qt runtime staged by windeployqt (deploy-stage target) is part of the MSI.
    install(DIRECTORY "${CMAKE_BINARY_DIR}/deploy/" DESTINATION bin OPTIONAL)
endif()

set(APP_ID "hassanxs.myvideodownloader")

if(WIN32)
    install(FILES packaging/windows/icon.ico
            DESTINATION share/icons RENAME ${APP_ID}.ico OPTIONAL)
elseif(APPLE)
    set_target_properties(my-video-downloader PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/packaging/macos/Info.plist.in"
        MACOSX_BUNDLE_ICON_FILE "AppIcon")
else()
    install(FILES packaging/linux/my-video-downloader.desktop
            DESTINATION share/applications
            RENAME ${APP_ID}.desktop)
    install(FILES packaging/linux/hassanxs.myvideodownloader.metainfo.xml
            DESTINATION share/metainfo)
    foreach(_size 16 24 32 48 64 128 256)
        install(FILES packaging/assets/icon-${_size}.png
                DESTINATION share/icons/hicolor/${_size}x${_size}/apps
                RENAME my-video-downloader.png)
    endforeach()
endif()

set(CPACK_PACKAGE_NAME "My Video Downloader")
set(CPACK_PACKAGE_VENDOR "hassanxs")
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "Independent, clean-room video downloader for Windows, macOS and Linux.")
set(CPACK_PACKAGE_HOMEPAGE_URL "https://github.com/hassanxs/my-video-downloader")
set(CPACK_PACKAGE_CONTACT "hassanxs")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")

if(WIN32)
    # MSI is built by packaging/windows/build-msi.ps1 (WiX) for proper
    # shortcuts; ZIP comes from CPack as a portable fallback.
    set(CPACK_GENERATOR "ZIP")
    # Fixed GUIDs so upgrades replace earlier versions cleanly.
    set(CPACK_WIX_PRODUCT_GUID "7C1E2F40-1B2A-4C3D-9E5F-6A7B8C9D0E11")
    set(CPACK_WIX_UPGRADE_GUID "1F2E3D4C-5B6A-4788-99A0-B1C2D3E4F506")
    set(CPACK_WIX_PRODUCT_ICON "${CMAKE_SOURCE_DIR}/packaging/assets/icon.ico")
    set(CPACK_WIX_LICENSE_RTF "${CMAKE_SOURCE_DIR}/packaging/windows/LICENSE.rtf")
    set(CPACK_WIX_PROPERTY_ARPURLINFOABOUT "https://github.com/hassanxs/my-video-downloader")
    set(CPACK_WIX_PROPERTY_ARPHELPLINK "https://github.com/hassanxs/my-video-downloader/issues")
    set(CPACK_WIX_PROPERTY_ARPCOMMENTS "Independent clean-room implementation.")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop;TGZ")
    set(CPACK_DMG_VOLUME_NAME "My Video Downloader")
    set(CPACK_DMG_FORMAT "UDZO")
else()
    set(CPACK_GENERATOR "DEB;RPM;TGZ")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "hassanxs")
    set(CPACK_DEBIAN_PACKAGE_SECTION "net")
    # Qt6 runtime package names differ across releases (the "t64" ABI suffix).
    # The AppImage is the dependency-free option when these don't resolve.
    set(CPACK_DEBIAN_PACKAGE_DEPENDS
        "libqt6core6 | libqt6core6t64, libqt6gui6 | libqt6gui6t64, "
        "libqt6qml6 | libqt6qml6t64, libqt6quick6 | libqt6quick6t64, "
        "libqt6network6 | libqt6network6t64, libqt6sql6-sqlite, "
        "libqt6webengine6 | libqt6webenginecore6t64 | libqt6webenginequick6t64, "
        "ffmpeg")
    set(CPACK_RPM_PACKAGE_LICENSE "MIT")
    set(CPACK_RPM_PACKAGE_GROUP "Applications/Multimedia")
    set(CPACK_RPM_PACKAGE_REQUIRES "qt6-qtbase >= 6.8, qt6-qtdeclarative >= 6.8, qt6-qtwebengine >= 6.8, ffmpeg")
endif()

include(CPack)
