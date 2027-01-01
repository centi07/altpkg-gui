cmake_minimum_required(VERSION 3.21)
project(altpkg-gui VERSION 0.11.11 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

include(CTest)
include(GNUInstallDirs)
find_package(Qt6 6.4 REQUIRED COMPONENTS Network Widgets LinguistTools)
find_package(qtermwidget6 REQUIRED)
qt_standard_project_setup()
add_compile_options(-Wall -Wextra)
add_compile_definitions(QT_NO_CAST_FROM_ASCII)

# Everything except main(), shared with the tests
add_library(gui STATIC
    src/altpkg.cpp src/altpkg.h
    src/checkdelegate.cpp src/checkdelegate.h
    src/cleaningpage.cpp src/cleaningpage.h
    src/commandlog.cpp src/commandlog.h
    src/detailspane.cpp src/detailspane.h
    src/emptystate.cpp src/emptystate.h
    src/splitter.h
    src/flagspage.cpp src/flagspage.h
    src/historypage.cpp src/historypage.h
    src/instance.cpp src/instance.h
    src/logspage.cpp src/logspage.h
    src/logview.cpp src/logview.h
    src/mainwindow.cpp src/mainwindow.h
    src/newspage.cpp src/newspage.h
    src/overlaypage.cpp src/overlaypage.h
    src/package.cpp src/package.h
    src/packagemodel.cpp src/packagemodel.h
    src/packagepage.cpp src/packagepage.h
    src/packagewindow.cpp src/packagewindow.h
    src/panel.cpp src/panel.h
    src/plandialog.cpp src/plandialog.h
    src/queuebar.cpp src/queuebar.h
    src/rootcommand.cpp src/rootcommand.h
    src/securitypage.cpp src/securitypage.h
    src/settings.cpp src/settings.h
    src/settingspage.cpp src/settingspage.h
    src/sidebar.cpp src/sidebar.h
    src/systemwatcher.cpp src/systemwatcher.h
    src/terminalwindow.cpp src/terminalwindow.h
    src/testinginstaller.cpp src/testinginstaller.h
    src/testingpage.cpp src/testingpage.h
    src/trayicon.cpp src/trayicon.h)
target_include_directories(gui PUBLIC src)
target_link_libraries(gui PUBLIC Qt6::Network Qt6::Widgets PRIVATE qtermwidget6)

qt_add_executable(altpkg-gui src/main.cpp)
target_link_libraries(altpkg-gui PRIVATE gui)
target_compile_definitions(altpkg-gui PRIVATE VERSION="${PROJECT_VERSION}")
qt_add_lrelease(altpkg-gui TS_FILES translations/altpkg-gui_pl.ts QM_FILES_OUTPUT_VARIABLE qm_files)
qt_add_resources(altpkg-gui translations PREFIX /i18n BASE ${CMAKE_CURRENT_BINARY_DIR} FILES ${qm_files})

install(TARGETS altpkg-gui)
# altpkg reads the settings only from here. Keep those of the user.
install(CODE "
    if(NOT EXISTS \"\$ENV{DESTDIR}/etc/altpkg/gui/gui.conf\")
        file(INSTALL \"${CMAKE_CURRENT_SOURCE_DIR}/data/gui.conf\" DESTINATION \"/etc/altpkg/gui\")
    endif()")
install(FILES data/altpkg-gui.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

# Ends at once unless the settings say that it stays in the tray
install(FILES data/altpkg-gui-tray.desktop DESTINATION /etc/xdg/autostart)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    qt_add_executable(tst_gui tests/tst_gui.cpp)
    target_link_libraries(tst_gui PRIVATE gui qtermwidget6 Qt6::Test)
    target_compile_definitions(tst_gui PRIVATE FAKE_ALTPKG="${CMAKE_CURRENT_SOURCE_DIR}/tests/fake-altpkg")
    add_test(NAME gui COMMAND tst_gui)
    set_tests_properties(gui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
endif()
