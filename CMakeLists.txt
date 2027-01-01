cmake_minimum_required(VERSION 3.25)

# The version is shown in the About dialog and in the properties of the exe.
project(ModelSwitcher VERSION 1.0 LANGUAGES CXX RC)

if(NOT MSVC)
    message(FATAL_ERROR "ModelSwitcher needs Windows and the Visual Studio C++ compiler (MSVC).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS Gui Network Qml Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.10)

configure_file(src/version.h.in version.h @ONLY)

qt_add_executable(ModelSwitcher WIN32
    resources/modelswitcher.rc
    src/main.cpp
    src/modelswitcher.cpp
    src/modelswitcher.h
    src/taskbardot.cpp
    src/taskbardot.h
)

set(qml_files
    qml/Main.qml
    qml/buttons/ConfigButton.qml
    qml/buttons/EjectButton.qml
    qml/buttons/ExpandButton.qml
    qml/buttons/GitHubButton.qml
    qml/buttons/GlassButton.qml
    qml/buttons/RedButton.qml
    qml/buttons/TitleButton.qml
    qml/dialogs/AboutDialog.qml
    qml/dialogs/EjectDialog.qml
    qml/dialogs/GlassDialog.qml
    qml/dialogs/SetupDialog.qml
    qml/icons/EjectIcon.qml
    qml/icons/InfoIcon.qml
    qml/style/FrostedGlass.qml
    qml/style/Glass.qml
    qml/style/GlassPanel.qml
    qml/style/GlassToolTip.qml
    qml/style/Theme.qml
    qml/window/BorderFlash.qml
    qml/window/ModelList.qml
    qml/window/ModelRow.qml
    qml/window/SpeedGraph.qml
    qml/window/TitleBar.qml
)
# The files belong to the root of the module, not to the folders that sort them in the source code.
foreach(file IN LISTS qml_files)
    cmake_path(GET file FILENAME name)
    set_source_files_properties(${file} PROPERTIES QT_RESOURCE_ALIAS ${name})
endforeach()
set_source_files_properties(qml/style/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(ModelSwitcher
    URI ModelSwitcher
    QML_FILES ${qml_files}
)

qt_add_resources(ModelSwitcher assets
    PREFIX /
    BASE resources
    FILES resources/modelswitcher.ico
)
qt_add_resources(ModelSwitcher prompt
    PREFIX /
    FILES docs/setup-prompt.txt
)

target_include_directories(ModelSwitcher PRIVATE
    src
    ${CMAKE_CURRENT_BINARY_DIR}
)
target_compile_definitions(ModelSwitcher PRIVATE
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)
# The disabled warnings are about Qt's headers (4702) and the code that Qt generates from the QML files (4864).
target_compile_options(ModelSwitcher PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:/W4 /external:anglebrackets /external:W0 /wd4702 /wd4864 /permissive- /utf-8 /MP>
)
target_link_libraries(ModelSwitcher PRIVATE
    Qt6::Gui
    Qt6::Network
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    d3d11
    dwmapi
    dxgi
    iphlpapi
    ws2_32
)

# After each build, the program can be started from its folder: Qt is next to it, and so are the model list,
# which it reads there, the documentation, which is for the user and their AI, and the licenses, which the About dialog opens.
set(windeployqt_options --qmldir "${CMAKE_CURRENT_SOURCE_DIR}/qml" --no-compiler-runtime --no-system-dxc-compiler --verbose 0)
add_custom_command(TARGET ModelSwitcher POST_BUILD
    COMMAND Qt6::windeployqt ${windeployqt_options} "$<TARGET_FILE:ModelSwitcher>"
    VERBATIM
)
# A target of its own, as it also has to run when only a list or a page has changed.
add_custom_target(copy_lists_and_docs ALL
    COMMAND ${CMAKE_COMMAND}
        "-DFROM=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DTO=$<TARGET_FILE_DIR:ModelSwitcher>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CopyListsAndDocs.cmake"
    VERBATIM
)

# The release: a zip with everything that a user needs, without the developer's own model list.
install(TARGETS ModelSwitcher RUNTIME DESTINATION .)
install(FILES README.md DESTINATION .)
install(DIRECTORY docs licenses DESTINATION .)
install(FILES LICENSE DESTINATION licenses RENAME LICENSE.txt)
install(CODE "
    execute_process(
        COMMAND \"$<TARGET_FILE:Qt6::windeployqt>\" --release --qmldir \"${CMAKE_CURRENT_SOURCE_DIR}/qml\"
            --no-compiler-runtime --no-system-dxc-compiler --verbose 0 \"\${CMAKE_INSTALL_PREFIX}/ModelSwitcher.exe\"
        COMMAND_ERROR_IS_FATAL ANY
    )
    # A part of Windows, which windeployqt copies from there. Every Windows that Qt supports has it.
    file(REMOVE \"\${CMAKE_INSTALL_PREFIX}/icuuc.dll\")
")
set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
include(InstallRequiredSystemLibraries)

set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_FILE_NAME "ModelSwitcher-${PROJECT_VERSION}")
include(CPack)
