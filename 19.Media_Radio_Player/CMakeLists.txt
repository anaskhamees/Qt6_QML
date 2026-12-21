cmake_minimum_required(VERSION 3.16)

project(audio_player_live VERSION 0.1 LANGUAGES CXX)

find_package(Qt6 REQUIRED COMPONENTS Quick Multimedia Network Svg)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(appaudio_player_live
    main.cpp
)

# Every SVG in icons/ is embedded. RESOURCES needs files, not a folder,
# so CMake collects them. CONFIGURE_DEPENDS re-checks the folder on each
# build: adding or deleting an icon needs no CMake edit.
file(GLOB ICON_FILES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} icons/*.svg)

# Theme.qml is a singleton: one shared instance, used as Theme.dp(...)
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(appaudio_player_live
    URI audio_player_live
    QML_FILES
        Main.qml
        qml/Theme.qml
        qml/IconButton.qml
        qml/NowPlaying.qml
        qml/ProgressRow.qml
        qml/ControlBar.qml
        qml/SourceButtons.qml
        qml/TransportControls.qml
        qml/VolumeControl.qml
        qml/StationPopup.qml
        qml/PodcastPopup.qml
        qml/ErrorBanner.qml
    SOURCES
        audioplayer.h audioplayer.cpp
        podcastmanager.h podcastmanager.cpp
    RESOURCES
        ${ICON_FILES}
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(appaudio_player_live PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.appaudio_player_live
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(appaudio_player_live
    PRIVATE Qt6::Quick Qt6::Multimedia Qt6::Network Qt6::Svg
)

include(GNUInstallDirs)
install(TARGETS appaudio_player_live
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
