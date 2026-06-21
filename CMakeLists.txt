cmake_minimum_required(VERSION 3.19)
project(Archiver LANGUAGES CXX)   # ← таргет только латиница

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

# ============================================
# ИКОНКА ДЛЯ MAC
# ============================================

set(MACOSX_ICON_FILE "${CMAKE_CURRENT_SOURCE_DIR}/resources/appicon.icns")

set_source_files_properties(${MACOSX_ICON_FILE} PROPERTIES
    MACOSX_PACKAGE_LOCATION "Resources"
)

# 3. Таргет — только латиница
qt_add_executable(Archiver   # ← только латиница
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    rlecompressor.h
    rlecompressor.cpp
    huffmancompressor.h
    huffmancompressor.cpp
    ${MACOSX_ICON_FILE}
)

target_link_libraries(Archiver
    PRIVATE
        Qt::Core
        Qt::Widgets
)

# 4. Настройки бандла
set_target_properties(Archiver PROPERTIES
    MACOSX_BUNDLE_ICON_FILE "appicon.icns"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist"
    OUTPUT_NAME "СЫЫЫ"   # ← вот здесь задаётся имя приложения!
)

# 5. Копирование иконки
if(APPLE)
    add_custom_command(TARGET Archiver POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy
            ${CMAKE_CURRENT_SOURCE_DIR}/resources/appicon.icns
            $<TARGET_BUNDLE_DIR:Archiver>/Contents/Resources/appicon.icns
        COMMENT "Copying app icon to bundle Resources"
    )
endif()

# ============================================
# УСТАНОВКА
# ============================================

install(TARGETS Archiver
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Archiver
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})