# A Debian package of the dashboard app (lesson 22).
#
#   cmake --preset release -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3/gcc_64
#   cmake --build --preset release
#   cpack --config build/release/CPackConfig.cmake -G DEB
#
# The package carries the Qt 6.8.3 libraries, plugins and QML modules that the
# app needs, copied by the Qt deployment script, so Qt does not have to be
# installed on the computer where the package is installed.
# See docs/PACKAGING.md for the details and for the license notices.

if(NOT TARGET lesson_22_dashboard)
    return()
endif()

set(dashboard_app lesson_22_dashboard)
set(dashboard_package qtqml-tutorial-dashboard)
set(dashboard_prefix "/opt/${dashboard_package}")

# The program finds the Qt libraries in ../lib, next to the folder of the program.
set_target_properties(${dashboard_app} PROPERTIES
    INSTALL_RPATH "$ORIGIN/../lib"
    BUILD_WITH_INSTALL_RPATH FALSE)

install(TARGETS ${dashboard_app} RUNTIME DESTINATION bin)

qt_generate_deploy_qml_app_script(
    TARGET ${dashboard_app}
    OUTPUT_SCRIPT dashboard_deploy_script
    NO_TRANSLATIONS
    NO_UNSUPPORTED_PLATFORM_ERROR)
install(SCRIPT "${dashboard_deploy_script}")

# The deployment scans every QML file in the folder of the lesson, also the tests.
# The test modules of Qt are not needed to run the app, so they are removed again.
install(CODE "
    set(root \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}\")
    file(REMOVE_RECURSE \"\${root}/qml/QtTest\")
    file(GLOB test_libraries \"\${root}/lib/libQt6Test.so*\" \"\${root}/lib/libQt6QuickTest.so*\")
    file(REMOVE \${test_libraries})
")

# License notices: the license of this repository, the notice about Qt, and the
# texts of the licenses. The texts come from the Debian base files of the
# computer that builds the package.
set(dashboard_doc_dir "share/doc/${dashboard_package}")
install(FILES "${CMAKE_SOURCE_DIR}/LICENSE" DESTINATION "${dashboard_doc_dir}" RENAME LICENSE.MIT)
install(FILES "${CMAKE_SOURCE_DIR}/packaging/THIRD_PARTY_NOTICES.txt" DESTINATION "${dashboard_doc_dir}")
install(FILES "${CMAKE_SOURCE_DIR}/packaging/copyright" DESTINATION "${dashboard_doc_dir}")
foreach(license_text LGPL-3 GPL-3)
    if(EXISTS "/usr/share/common-licenses/${license_text}")
        install(FILES "/usr/share/common-licenses/${license_text}" DESTINATION "${dashboard_doc_dir}" RENAME "LICENSE.${license_text}")
    else()
        message(STATUS "The text ${license_text} was not found in /usr/share/common-licenses, so the package would miss it")
    endif()
endforeach()

# CPack
set(CPACK_GENERATOR DEB)
set(CPACK_PACKAGE_NAME "${dashboard_package}")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Sensor dashboard of the Qt Quick tutorial")
set(CPACK_PACKAGE_VENDOR "QtQmlTutorialCpp")
set(CPACK_PACKAGING_INSTALL_PREFIX "${dashboard_prefix}")
set(CPACK_PACKAGE_CONTACT "QtQmlTutorialCpp <noreply@users.noreply.github.com>")
set(CPACK_DEBIAN_PACKAGE_SECTION "x11")
set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
# Only the libraries of the system that Qt itself needs. Qt is in the package.
string(JOIN ", " dashboard_depends
    "libc6 (>= 2.34)" "libstdc++6 (>= 13)" "libgcc-s1"
    "libdbus-1-3" "libegl1" "libgl1" "libopengl0" "libfontconfig1" "libfreetype6"
    "libglib2.0-0t64 | libglib2.0-0" "libpng16-16t64 | libpng16-16"
    "libx11-6" "libx11-xcb1" "libxcb1" "libxcb-cursor0" "libxcb-glx0" "libxcb-icccm4"
    "libxcb-image0" "libxcb-keysyms1" "libxcb-randr0" "libxcb-render0" "libxcb-render-util0"
    "libxcb-shape0" "libxcb-shm0" "libxcb-sync1" "libxcb-util1" "libxcb-xfixes0" "libxcb-xkb1"
    "libxkbcommon0" "libxkbcommon-x11-0" "libzstd1" "zlib1g")
set(CPACK_DEBIAN_PACKAGE_DEPENDS "${dashboard_depends}")
set(CPACK_STRIP_FILES OFF)
include(CPack)
