cmake_minimum_required(VERSION 3.16)

project(hello_translation VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS
    Quick
    LinguistTools)

qt_standard_project_setup(REQUIRES 6.8
    I18N_SOURCE_LANGUAGE en
    I18N_TRANSLATED_LANGUAGES ar
)
qt_add_executable(apphello_translation
    main.cpp
)

qt_add_qml_module(apphello_translation
    URI hello_translation
    QML_FILES
        Main.qml
)

qt_add_translations(apphello_translation

    TS_FILE_BASE qml

    TS_FILE_DIR i18n

    RESOURCE_PREFIX
        /qt/qml/hello_translation/i18n
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(apphello_translation PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.apphello_translation
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(apphello_translation
    PRIVATE Qt6::Quick
)

include(GNUInstallDirs)
install(TARGETS apphello_translation
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
