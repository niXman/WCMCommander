if ( WCM_DEP_VARIANT STREQUAL "static" )
    set(CMAKE_FIND_LIBRARY_SUFFIXES
        ${CMAKE_STATIC_LIBRARY_SUFFIX}
        ${CMAKE_FIND_LIBRARY_SUFFIXES}
    )
    set(CMAKE_LINK_SEARCH_START_STATIC ON)
    set(CMAKE_LINK_SEARCH_END_STATIC ON)
endif()

set(WCM_BUILD_ARCHIVE_PLUGIN OFF)
set(WCM_BUILD_SFTP_PLUGIN OFF)
set(WCM_SFTP_LIBS "")
# Static deps: compile enabled plugins into wcm. Shared deps: separate MODULE DLLs/.so.
set(WCM_PLUGINS_BUILTIN OFF)
if ( WCM_DEP_VARIANT STREQUAL "static" )
    set(WCM_PLUGINS_BUILTIN ON)
endif()

set(WCM_ARCHIVE_LIBS "")
set(WCM_ARCHIVE_INCLUDE_DIRS "")

if ( MINGW )
    option(WITH_LIBSSH2 "Build SFTP VFS plugin (libssh2)" ON)
    option(WITH_LIBARCHIVE "Build archive VFS plugin (libarchive)" ON)

    set(wcm_LIBS gdi32 comdlg32 ws2_32 wsock32 mpr crypt32)

    if ( WITH_LIBSSH2 )
        find_package(SSH2)
        if ( NOT SSH2_FOUND )
            message(FATAL_ERROR
                "libssh2 not found. Install it or disable WITH_LIBSSH2")
        endif()
        set(WCM_BUILD_SFTP_PLUGIN ON)
        list(APPEND WCM_SFTP_LIBS ${SSH2_LIBRARY})

        find_package(OpenSSL)
        if ( OpenSSL_FOUND )
            list(APPEND WCM_SFTP_LIBS OpenSSL::SSL OpenSSL::Crypto)
        else()
            find_library(WCM_SSL_LIBRARY NAMES ssl ssleay32)
            find_library(WCM_CRYPTO_LIBRARY NAMES crypto libeay32)
            if ( WCM_SSL_LIBRARY AND WCM_CRYPTO_LIBRARY )
                list(APPEND WCM_SFTP_LIBS ${WCM_SSL_LIBRARY} ${WCM_CRYPTO_LIBRARY})
            endif()
        endif()
        find_package(ZLIB)
        if ( ZLIB_FOUND )
            list(APPEND WCM_SFTP_LIBS ZLIB::ZLIB)
        else()
            find_library(WCM_Z_LIBRARY NAMES z zlib)
            if ( WCM_Z_LIBRARY )
                list(APPEND WCM_SFTP_LIBS ${WCM_Z_LIBRARY})
            endif()
        endif()
        message(STATUS "libssh2 SFTP plugin enabled")
    else()
        message(STATUS "libssh2 SFTP plugin disabled")
    endif()

    if ( WITH_LIBARCHIVE )
        find_package(LibArchive)
        if ( NOT LibArchive_FOUND )
            message(FATAL_ERROR
                "LibArchive not found. Install it or disable WITH_LIBARCHIVE")
        endif()
        set(WCM_BUILD_ARCHIVE_PLUGIN ON)
        set(WCM_ARCHIVE_INCLUDE_DIRS ${LibArchive_INCLUDE_DIRS})
        set(WCM_ARCHIVE_LIBS ${LibArchive_LIBRARIES})
        if ( WCM_DEP_VARIANT STREQUAL "static" )
            # FindLibArchive does not pull Libs.private; resolve via pkg-config.
            find_package(PkgConfig)
            if ( PkgConfig_FOUND )
                pkg_check_modules(WCM_ARCHIVE_PC libarchive)
                if ( WCM_ARCHIVE_PC_FOUND )
                    execute_process(
                        COMMAND ${PKG_CONFIG_EXECUTABLE} --libs --static libarchive
                        OUTPUT_VARIABLE WCM_ARCHIVE_STATIC_LIBS
                        OUTPUT_STRIP_TRAILING_WHITESPACE
                        RESULT_VARIABLE WCM_ARCHIVE_PC_RC
                    )
                    if ( WCM_ARCHIVE_PC_RC EQUAL 0 AND WCM_ARCHIVE_STATIC_LIBS )
                        separate_arguments(WCM_ARCHIVE_STATIC_LIBS
                            NATIVE_COMMAND "${WCM_ARCHIVE_STATIC_LIBS}")
                        set(WCM_ARCHIVE_LIBS ${WCM_ARCHIVE_STATIC_LIBS})
                    endif()
                endif()
            endif()
        endif()
        message(STATUS "LibArchive plugin enabled, VERSION=${LibArchive_VERSION}")
    else()
        message(STATUS "LibArchive plugin disabled")
    endif()

    if ( WCM_DEP_VARIANT STREQUAL "static" )
        list(APPEND wcm_LIBS -static -static-libgcc -static-libstdc++)
    else()
        list(APPEND wcm_LIBS -static-libgcc -static-libstdc++)
    endif()

    add_compile_options( -g -fno-omit-frame-pointer )
elseif ( NOT MINGW )
    find_package(Threads)
    find_package(X11)

    option(WITH_FREETYPE "Enable freetype support" ON)
    option(WITH_LIBSSH2 "Build SFTP VFS plugin (libssh2)" ON)
    option(WITH_LIBARCHIVE "Build archive VFS plugin (libarchive)" ON)

    if ( MSVC )
        option(WITH_SMBCLIENT "Enable samba support" OFF)
    else()
        option(WITH_SMBCLIENT "Enable samba support" ON)
    endif()

    include_directories(${X11_X11_INCLUDE_PATH})
    set(wcm_LIBS ${CMAKE_THREAD_LIBS_INIT} ${X11_X11_LIB} ${CMAKE_DL_LIBS})

    if ( WITH_FREETYPE )
        find_package(Freetype)
        if ( NOT FREETYPE_FOUND )
            message(FATAL_ERROR
                "Freetype not found. Install it or disable WITH_FREETYPE")
        endif()
        add_definitions(-DUSEFREETYPE)
        include_directories(${FREETYPE_INCLUDE_DIRS})
        list(APPEND wcm_LIBS ${FREETYPE_LIBRARIES})
        message(STATUS "Freetype support enabled")
    else()
        message(STATUS "Freetype support disabled")
    endif()

    if ( WITH_LIBSSH2 )
        find_package(SSH2)
        if ( NOT SSH2_FOUND )
            message(FATAL_ERROR
                "libssh2 not found. Install it or disable WITH_LIBSSH2")
        endif()
        set(WCM_BUILD_SFTP_PLUGIN ON)
        list(APPEND WCM_SFTP_LIBS ${SSH2_LIBRARY})
        message(STATUS "libssh2 SFTP plugin enabled")
    else()
        message(STATUS "libssh2 SFTP plugin disabled")
    endif()

    if ( WITH_SMBCLIENT )
        find_package(SMBClient)
        if ( NOT SMBCLIENT_FOUND )
            message(FATAL_ERROR
                "libsmbclient not found. Install it or disable WITH_SMBCLIENT")
        endif()
        add_definitions(-DLIBSMBCLIENT_EXIST)
        include_directories(${SMBCLIENT_INCLUDE_DIR})
        list(APPEND wcm_LIBS ${SMBCLIENT_LIBRARY})
        message(STATUS "smbclient support enabled")
    else()
        message(STATUS "smbclient support disabled")
    endif()

    if ( WITH_LIBARCHIVE )
        find_package(LibArchive)
        if ( NOT LibArchive_FOUND )
            message(FATAL_ERROR
                "LibArchive not found. Install it or disable WITH_LIBARCHIVE")
        endif()
        set(WCM_BUILD_ARCHIVE_PLUGIN ON)
        set(WCM_ARCHIVE_INCLUDE_DIRS ${LibArchive_INCLUDE_DIRS})
        set(WCM_ARCHIVE_LIBS ${LibArchive_LIBRARIES})
        message(STATUS "LibArchive plugin enabled, VERSION=${LibArchive_VERSION}")
    else()
        set(WCM_BUILD_ARCHIVE_PLUGIN OFF)
        message(STATUS "LibArchive plugin disabled")
    endif()

    if ( WCM_DEP_VARIANT STREQUAL "static" AND NOT MSVC )
        list(APPEND wcm_LIBS -static-libgcc -static-libstdc++)
    endif()
endif()

set(BINDIR bin CACHE STRING "directory where to install binary files")
set(DESKTOPDIR share/applications CACHE STRING
    "directory where to install .desktop files")
set(PIXMAPDIR share/pixmaps CACHE STRING "directory where to install pixmaps")
# MinGW/Carbide: <prefix>/wcm next to bin/. Unix FHS: <prefix>/share/wcm.
if ( MINGW )
    set(DATADIR wcm CACHE STRING "directory where to install data")
else()
    set(DATADIR share/wcm CACHE STRING "directory where to install data")
endif()

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/libconf_ux.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/libconf_ux.h
)
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/wcm-version.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/wcm-version.h
    @ONLY
)

include_directories(${CMAKE_CURRENT_BINARY_DIR})
include_directories(BEFORE wal swl vfs utf8proc .)
add_definitions(-D_FILE_OFFSET_BITS=64)
add_definitions(-DUNIX_CONFIG_DIR_PATH="${CMAKE_INSTALL_PREFIX}/${DATADIR}")

if ( MSVC )
    include_directories(../libssh2)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W3 /EHsc /RTCc /RTC1 /GS /GR /Oy /Qpar /MP /MTd")
    set(CMAKE_EXE_LINKER_FLAGS
        "/SUBSYSTEM:WINDOWS /NODEFAULTLIB:libcmt /ignore:4099")
    list(APPEND wcm_LIBS
        Ws2_32
        Mpr
        ../../libssh2/static32/libssh2
        ../../libssh2/static32/ssleay32
        ../../libssh2/static32/libeay32
        ../../libssh2/static32/zlib
    )
else()
    set(CMAKE_CXX_FLAGS
        "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wno-unused-parameter -Wno-unknown-pragmas")
endif()

set(_wcm_sanitizer_flags "")
if ( WCM_ENABLE_ASAN )
    if ( MSVC )
        message(FATAL_ERROR "WCM_ENABLE_ASAN is not supported with MSVC in this project")
    endif()
    list(APPEND _wcm_sanitizer_flags -fsanitize=address -fno-omit-frame-pointer)
    message(STATUS "AddressSanitizer enabled")
endif()
if ( WCM_ENABLE_UBSAN )
    if ( MSVC )
        message(FATAL_ERROR "WCM_ENABLE_UBSAN is not supported with MSVC in this project")
    endif()
    list(APPEND _wcm_sanitizer_flags -fsanitize=undefined -fno-omit-frame-pointer)
    message(STATUS "UndefinedBehaviorSanitizer enabled")
endif()
if ( _wcm_sanitizer_flags )
    if ( WCM_DEP_VARIANT STREQUAL "static" )
        message(WARNING
            "Sanitizers with WCM_DEP_VARIANT=static are often broken; prefer shared")
    endif()
    add_compile_options(${_wcm_sanitizer_flags})
    add_link_options(${_wcm_sanitizer_flags})
endif()

if ( MINGW OR MSVC )
    set(wcm_PLATFORM_SOURCES
        ext-app-win.cpp
        swl/swl_wincoreMS.cpp
        w32cons.cpp
        w32util.cpp
    )
else()
    set(wcm_PLATFORM_SOURCES
        ext-app-ux.cpp
        fontdlg.cpp
        shell.cpp
        swl/swl_wincoreUX.cpp
        terminal.cpp
        utf8proc/utf8proc.c
    )
endif()

set(wcm_COMMON_SOURCES
    nc.cpp
    panel.cpp

    charsetdlg.cpp
    color-style.cpp
    dircalc.cpp
    dlg-ctrl-l.cpp
    eloadsave.cpp
    globals.cpp
    fileassociations.cpp
    fileattributes.cpp
    filehighlighting.cpp
    fileopers.cpp
    filesearch.cpp
    ftplogon.cpp
    help.cpp
    helpres.cpp
    ltext.cpp
    ncdialogs.cpp
    ncedit.cpp
    ncfonts.cpp
    nchistory.cpp
    ncview.cpp
    ncwin.cpp
    operthread.cpp
    operwin.cpp
    panel.cpp
    panel_list.cpp
    search-dlg.cpp
    search-tools.cpp
    shell-tools.cpp
    shl.cpp
    fsprompt.cpp
    path-list.cpp
    folder-shortcuts.cpp
    folder-history.cpp
    view-history.cpp
    drive-dlg.cpp
    file-util.cpp
    file-exec.cpp
    plugin/plugin.cpp
    plugin/plugin_host.cpp
    nceditline.cpp
    smblogon.cpp
    strconfig.cpp
    string-util.cpp
    strmasks.cpp
    swl/swl_button.cpp
    swl/swl_editline.cpp
    swl/swl_combobox.cpp
    swl/swl_layout.cpp
    swl/swl_menubox.cpp
    swl/swl_menutextinfo.cpp
    swl/swl_popupmenu.cpp
    swl/swl_sbutton.cpp
    swl/swl_scrollbar.cpp
    swl/swl_staticlabel.cpp
    swl/swl_textlist.cpp
    swl/swl_vlist.cpp
    swl/swl_winbase.cpp
    swl/swl_wincore.cpp
    t-emulator.cpp
    tcp_sock.cpp
    termwin.cpp
    toolbar.cpp
    unicode_lc.cpp
    usermenu.cpp
    ux_util.cpp
    vfs/vfs-ftp.cpp
    vfs/vfs-smb.cpp
    vfs/vfs-tmp.cpp
    vfs/vfs-uri.cpp
    vfs/vfs.cpp
    vfs/vfspath.cpp
    wal/wal.cpp
    wal/wal_charset.cpp
    wal/wal_exceptions.cpp
    wal/wal_files.cpp
    wal/wal_sys_api.cpp
    wal/wal_tmpls.cpp
    wcm-config.cpp
    urlparser/LUrlParser.cpp
)

set(wcm_HEADERS
    charsetdlg.h
    color-style.h
    dircalc.h
    dlg-ctrl-l.h
    eloadsave.h
    ext-app.h
    globals.h
    fileassociations.h
    fileattributes.h
    filehighlighting.h
    fileopers.h
    filesearch.h
    fontdlg.h
    ftplogon.h
    help.h
    libconf.h
    ltext.h
    mfile.h
    nc.h
    ncdialogs.h
    ncedit.h
    ncfonts.h
    nchistory.h
    ncview.h
    ncwin.h
    operthread.h
    operwin.h
    panel.h
    panel_list.h
    search-dlg.h
    search-tools.h
    sftpdlg.h
    shell-tools.h
    shell.h
    shl.h
    path-list.h
    folder-shortcuts.h
    folder-history.h
    view-history.h
    drive-dlg.h
    file-util.h
    file-exec.h
    plugin/plugin.h
    plugin/plugin_host.h
    plugin/wcm_plugin_abi.h
    nceditline.h
    smblogon.h
    strconfig.h
    string-util.h
    swl/swl.h
    swl/swl_internal.h
    swl/swl_layout.h
    swl/swl_winbase.h
    swl/swl_wincore.h
    swl/swl_wincore_internal.h
    t-emulator.h
    tcp_sock.h
    terminal.h
    termwin.h
    toolbar.h
    usermenu.h
    ux_util.h
    vfs/vfs-ftp.h
    vfs/vfs-sftp.h
    vfs/vfs-smb.h
    vfs/vfs-tmp.h
    vfs/vfs-uri.h
    vfs/vfs.h
    vfs/vfspath.h
    wal/wal.h
    wal/wal_sys_api.h
    wal/wal_tmpls.h
    wcm-config.h
    urlparser/LUrlParser.h
)

set(wcm_RESOURCES "")
if ( MINGW OR MSVC )
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/wcm.rc.in
        ${CMAKE_CURRENT_BINARY_DIR}/wcm.rc
        @ONLY
    )
    list(APPEND wcm_RESOURCES ${CMAKE_CURRENT_BINARY_DIR}/wcm.rc)
endif()

add_executable(wcm
    ${wcm_COMMON_SOURCES}
    ${wcm_PLATFORM_SOURCES}
    ${wcm_HEADERS}
    ${wcm_RESOURCES}
)
target_link_libraries(wcm ${wcm_LIBS})
if ( MINGW )
    target_link_options(wcm PRIVATE
        -mwindows
        -Wl,--export-all-symbols
        -Wl,--exclude-libs=libgcc_eh.a
        -Wl,--exclude-libs=libgcc.a
        -Wl,--exclude-libs=libstdc++.a
        -Wl,--out-implib,$<TARGET_FILE_DIR:wcm>/libwcm.dll.a
    )
elseif ( NOT MSVC )
    target_link_options(wcm PRIVATE -rdynamic)
endif()

if ( WCM_BUILD_ARCHIVE_PLUGIN )
    if ( WCM_PLUGINS_BUILTIN )
        target_sources(wcm PRIVATE plugin/plugin-archive.cpp)
        target_include_directories(wcm PRIVATE ${WCM_ARCHIVE_INCLUDE_DIRS})
        target_link_libraries(wcm ${WCM_ARCHIVE_LIBS})
        if ( MINGW )
            target_link_libraries(wcm ws2_32 crypt32 gdi32 bcrypt)
        endif()
        target_compile_definitions(wcm PRIVATE WCM_HAS_BUILTIN_ARCHIVE)
        set_property(SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/plugin/plugin-archive.cpp
            APPEND PROPERTY COMPILE_DEFINITIONS WCM_PLUGIN_BUILTIN)
        message(STATUS "LibArchive plugin: builtin into wcm")
    else()
        add_library(wcm_archive MODULE plugin/plugin-archive.cpp)
        target_include_directories(wcm_archive PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/wal
            ${CMAKE_CURRENT_SOURCE_DIR}/swl
            ${CMAKE_CURRENT_SOURCE_DIR}/vfs
            ${WCM_ARCHIVE_INCLUDE_DIRS}
        )
        target_link_libraries(wcm_archive PRIVATE ${WCM_ARCHIVE_LIBS})
        if ( MINGW )
            target_link_libraries(wcm_archive PRIVATE
                "$<TARGET_FILE_DIR:wcm>/libwcm.dll.a"
                gdi32 ws2_32 crypt32 bcrypt
                -static-libgcc
            )
            add_dependencies(wcm_archive wcm)
        endif()
        set_target_properties(wcm_archive PROPERTIES
            PREFIX ""
            OUTPUT_NAME "wcm_archive"
            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
        )
        add_custom_command(TARGET wcm_archive POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:wcm>/plugins"
            COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:wcm_archive>"
                "$<TARGET_FILE_DIR:wcm>/plugins/$<TARGET_FILE_NAME:wcm_archive>"
            COMMENT "Install wcm_archive plugin next to wcm"
        )
        if ( NOT MSVC )
            install(TARGETS wcm_archive LIBRARY DESTINATION ${BINDIR}/plugins)
        endif()
        message(STATUS "LibArchive plugin: MODULE")
    endif()
endif()

if ( WCM_BUILD_SFTP_PLUGIN )
    set(WCM_SFTP_SOURCES
        plugin/plugin-sftp.cpp
        sftpdlg.cpp
        vfs/vfs-sftp2.cpp
    )
    if ( WCM_PLUGINS_BUILTIN )
        target_sources(wcm PRIVATE ${WCM_SFTP_SOURCES})
        target_include_directories(wcm PRIVATE ${SSH2_INCLUDE_DIR})
        # System libs after OpenSSL/libssh2 so static .a resolves Cert*/WSA*.
        target_link_libraries(wcm ${WCM_SFTP_LIBS})
        if ( MINGW )
            target_link_libraries(wcm ws2_32 crypt32 gdi32)
        endif()
        target_compile_definitions(wcm PRIVATE
            LIBSSH2_EXIST
            WCM_HAS_BUILTIN_SFTP
        )
        set_property(SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/plugin/plugin-sftp.cpp
            APPEND PROPERTY COMPILE_DEFINITIONS WCM_PLUGIN_BUILTIN)
        message(STATUS "libssh2 SFTP plugin: builtin into wcm")
    else()
        add_library(wcm_sftp MODULE ${WCM_SFTP_SOURCES})
        target_compile_definitions(wcm_sftp PRIVATE LIBSSH2_EXIST)
        target_include_directories(wcm_sftp PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/wal
            ${CMAKE_CURRENT_SOURCE_DIR}/swl
            ${CMAKE_CURRENT_SOURCE_DIR}/vfs
            ${SSH2_INCLUDE_DIR}
        )
        target_link_libraries(wcm_sftp PRIVATE ${WCM_SFTP_LIBS})
        if ( MINGW )
            # Static OpenSSL pulls Cert* from crypt32 (Libs.private in libcrypto.pc).
            target_link_libraries(wcm_sftp PRIVATE
                "$<TARGET_FILE_DIR:wcm>/libwcm.dll.a"
                gdi32 ws2_32 crypt32
                -static-libgcc
            )
            add_dependencies(wcm_sftp wcm)
        endif()
        set_target_properties(wcm_sftp PROPERTIES
            PREFIX ""
            OUTPUT_NAME "wcm_sftp"
            LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
        )
        add_custom_command(TARGET wcm_sftp POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:wcm>/plugins"
            COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:wcm_sftp>"
                "$<TARGET_FILE_DIR:wcm>/plugins/$<TARGET_FILE_NAME:wcm_sftp>"
            COMMENT "Install wcm_sftp plugin next to wcm"
        )
        if ( NOT MSVC )
            install(TARGETS wcm_sftp LIBRARY DESTINATION ${BINDIR}/plugins)
        endif()
        message(STATUS "libssh2 SFTP plugin: MODULE")
    endif()
endif()

if ( NOT MSVC )
    install(TARGETS wcm RUNTIME DESTINATION ${BINDIR})
    install(FILES ${PROJECT_SOURCE_DIR}/install-files/share/applications/wcm.desktop
        DESTINATION ${DESKTOPDIR})
    install(FILES ${PROJECT_SOURCE_DIR}/install-files/share/pixmaps/wcm.png
        DESTINATION ${PIXMAPDIR})
    install(DIRECTORY ${PROJECT_SOURCE_DIR}/shared/wcm/
        DESTINATION ${DATADIR})
endif()

if ( MSVC )
    set(wcm_ALL_FILES
        ${wcm_COMMON_SOURCES}
        ${wcm_PLATFORM_SOURCES}
        ${wcm_HEADERS}
        ${wcm_RESOURCES}
    )
    macro(SETUP_SOURCE_GROUPS SRC_FILES)
        foreach(FILE ${SRC_FILES})
            get_filename_component(PARENT_DIR "${FILE}" PATH)
            string(REGEX REPLACE "(\\./)?(src|include)/?" "" GROUP "${PARENT_DIR}")
            string(REPLACE "/" "\\" GROUP "${GROUP}")
            if ( "${FILE}" MATCHES ".*\\.cpp" )
                set(GROUP "Source Files\\${GROUP}")
            elseif ( "${FILE}" MATCHES ".*\\.h" )
                set(GROUP "Header Files\\${GROUP}")
            elseif ( "${FILE}" MATCHES ".*\\.rc" )
                set(GROUP "Windows Resources\\${GROUP}")
            endif()
            source_group("${GROUP}" FILES "${FILE}")
        endforeach()
    endmacro()
    SETUP_SOURCE_GROUPS("${wcm_ALL_FILES}")
endif()
