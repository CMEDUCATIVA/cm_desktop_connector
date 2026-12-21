# SPDX-FileCopyrightText: 2017 Nextcloud GmbH and Nextcloud contributors
# SPDX-FileCopyrightText: 2012 ownCloud GmbH
# SPDX-License-Identifier: GPL-2.0-or-later
#
# keep the application name and short name the same or different for dev and prod build
# or some migration logic will behave differently for each build
if(NEXTCLOUD_DEV)
    set( APPLICATION_NAME       "NextcloudDev" )
    set( APPLICATION_SHORTNAME  "NextcloudDev" )
    set( APPLICATION_EXECUTABLE "nextclouddev" )
    set( APPLICATION_ICON_NAME  "Nextcloud" )
else()
    # CM Desktop Connector: el programa de escritorio de CMPROYECTOS-BIM (CMEDUCATIVA), basado en Nextcloud Desktop.
    # Sincroniza el Almacenamiento de cualquier CDE CMPROYECTOS-BIM (plugins/almacenamiento, pasarela del escritorio).
    set( APPLICATION_NAME       "CM Desktop Connector" )
    set( APPLICATION_SHORTNAME  "CMDesktopConnector" )
    set( APPLICATION_EXECUTABLE "cmdesktopconnector" )
    set( APPLICATION_ICON_NAME  "${APPLICATION_SHORTNAME}" )
endif()

set( APPLICATION_CONFIG_NAME "${APPLICATION_EXECUTABLE}" )
set( APPLICATION_DOMAIN     "cmeducativa.es" )
set( APPLICATION_VENDOR     "CMEDUCATIVA" )
# El número «cm.N» de la versión (CM-Desktop-Connector-35.0.50-cm.N-setup.exe) es el cuarto número de la versión del
# programa, 35.0.50.N (MIRALL_VERSION_BUILD, que VERSION.cmake respeta): el actualizador lo compara con el de update.xml.
# Se sube en cada release; admin/cmdc/publicar_release.py y el instalador lo leen de aquí.
set( CMDC_VERSION_CM 12 )
set( MIRALL_VERSION_BUILD ${CMDC_VERSION_CM} )
# Lo que consulta el actualizador (NSISUpdater, Windows): update.xml de la última release de GitHub, con la versión y el
# enlace al instalador; lo publica admin/cmdc/publicar_release.py. GitHub ignora los parámetros que añade
# Updater::getQueryParams() y redirige a la descarga. Variable normal, no de caché, para que una compilación ya
# configurada no conserve un valor anterior.
set( APPLICATION_UPDATE_URL "https://github.com/CMEDUCATIVA/cm_desktop_connector/releases/latest/download/update.xml" )
set( APPLICATION_HELP_URL   "https://github.com/CMEDUCATIVA/cm-desktop-connector-releases" CACHE STRING "URL for the help menu" )

# Default macOS builds (Nextcloud + NextcloudDev) use the Icon Composer (.icon)
# format for the app icon. That format can only be compiled by a recent enough
# toolchain (Xcode 26 ships the actool that understands .icon, and macOS 26
# provides the matching SDK), so we gate the modern pipeline on the build
# environment. Older environments — and branded customer builds, which use a
# different APPLICATION_NAME and ship their own colourful icon SVG — fall back
# to the historical Inkscape + ECM (ecm_add_app_icon) .icns pipeline instead.
#
# The Xcode/actool version is the real capability gate; the macOS check is a
# coarse secondary guard. Detection runs every configure and is intentionally
# NOT cached, so the decision self-heals once the build host is upgraded without
# requiring a clean reconfigure. Pass -DMACOS_USE_ICON_COMPOSER=ON/OFF to
# override auto-detection entirely.
if(APPLE)
    execute_process(COMMAND sw_vers -productVersion
        OUTPUT_VARIABLE _macos_product_version RESULT_VARIABLE _macos_ver_result
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    execute_process(COMMAND xcodebuild -version
        OUTPUT_VARIABLE _xcodebuild_version_raw RESULT_VARIABLE _xcode_ver_result
        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)

    set(MACOS_ICON_COMPOSER_TOOLCHAIN_SUPPORTED OFF)
    if(_macos_ver_result EQUAL 0 AND _xcode_ver_result EQUAL 0)
        string(REGEX MATCH "Xcode ([0-9]+\\.[0-9]+)" _ "${_xcodebuild_version_raw}")
        set(_xcode_version "${CMAKE_MATCH_1}")
        message(STATUS "Detected build environment: macOS ${_macos_product_version}, Xcode ${_xcode_version}")
        if(_macos_product_version VERSION_GREATER_EQUAL "26.5"
           AND _xcode_version VERSION_GREATER_EQUAL "26.5")
            set(MACOS_ICON_COMPOSER_TOOLCHAIN_SUPPORTED ON)
        endif()
    endif()

    if(NOT DEFINED MACOS_USE_ICON_COMPOSER)
        if((APPLICATION_NAME STREQUAL "Nextcloud" OR NEXTCLOUD_DEV)
           AND EXISTS "${CMAKE_SOURCE_DIR}/theme/colored/AppIcon.icon/icon.json"
           AND MACOS_ICON_COMPOSER_TOOLCHAIN_SUPPORTED)
            set(MACOS_USE_ICON_COMPOSER ON)
            message(STATUS "Using Icon Composer (.icon) format for the macOS app icon.")
        else()
            set(MACOS_USE_ICON_COMPOSER OFF)
        endif()
    endif()

    if(NOT MACOS_USE_ICON_COMPOSER)
        message(STATUS "macOS app icon: using legacy ECM .icns pipeline.")
        # Restore the macOS-specific (squircle) icon for the default builds so the
        # legacy pipeline emits Nextcloud-macOS.icns rather than the generic logo.
        # Branded builds keep their own ${APPLICATION_ICON_NAME}-icon.svg.
        if((APPLICATION_NAME STREQUAL "Nextcloud" OR NEXTCLOUD_DEV)
           AND EXISTS "${CMAKE_SOURCE_DIR}/theme/colored/Nextcloud-macOS-icon.svg")
            set(APPLICATION_ICON_NAME "Nextcloud-macOS")
            message(STATUS "Using macOS-specific application icon: ${APPLICATION_ICON_NAME}")
        endif()
    endif()
endif()

set( APPLICATION_ICON_SET   "SVG" )
set( APPLICATION_SERVER_URL "" CACHE STRING "URL for the server to use. If entered, the UI field will be pre-filled with it" )
set( APPLICATION_SERVER_URL_ENFORCE ON ) # If set and APPLICATION_SERVER_URL is defined, the server can only connect to the pre-defined URL
set( APPLICATION_REV_DOMAIN "es.cmeducativa.desktopconnector" )
set( APPLICATION_REV_DOMAIN_DBUS "desktopconnector.cmeducativa.es" )
set( DEVELOPMENT_TEAM "" CACHE STRING "Apple Development Team ID" )
set( APPLICATION_VIRTUALFILE_SUFFIX "cmdc" CACHE STRING "Virtual file suffix (not including the .)")
set( APPLICATION_OCSP_STAPLING_ENABLED OFF )
set( APPLICATION_FORBID_BAD_SSL OFF )

set( LINUX_PACKAGE_SHORTNAME "cmdesktopconnector" )
set( LINUX_APPLICATION_ID "${APPLICATION_REV_DOMAIN}.${LINUX_PACKAGE_SHORTNAME}")
if(LINUX)
    set( APPLICATION_ICON_NAME "${LINUX_APPLICATION_ID}" )
endif()

set( THEME_CLASS            "NextcloudTheme" )
set( WIN_SETUP_BITMAP_PATH  "${CMAKE_SOURCE_DIR}/admin/win/nsi" )

set( MAC_INSTALLER_BACKGROUND_FILE "${CMAKE_SOURCE_DIR}/admin/osx/installer-background.png" CACHE STRING "The MacOSX installer background image")

# set( THEME_INCLUDE          "${OEM_THEME_DIR}/mytheme.h" )
# set( APPLICATION_LICENSE    "${OEM_THEME_DIR}/license.txt )

## Updater options
# En Windows, el actualizador de Nextcloud: descarga el instalador nuevo y lo ejecuta en silencio al reiniciar. Variable
# normal, no opción de caché, para que una carpeta de compilación configurada antes con OFF lo encienda igual.
if(WIN32)
    set( BUILD_UPDATER ON )
else()
    option( BUILD_UPDATER "Build updater" OFF )
endif()

option( WITH_PROVIDERS "Build with providers list" OFF )

# Sin «Sign up» ni «Self-host» en el asistente (llevan a nextcloud.com): se escribe la dirección del CDE.
set( WIZARD_HIDE_SELF_HOST_BUTTON ON )
set( WIZARD_HIDE_SIGNUP_BUTTON ON )

# Solo archivos virtuales: ver todos los proyectos sin ocupar espacio; cada archivo se baja al abrirlo (UI-66 2.7).
# set() y no option(): la caché de CMake de una compilación anterior guardaba OFF.
set( ENFORCE_VIRTUAL_FILES_SYNC_FOLDER ON )
option( DISABLE_VIRTUAL_FILES_SYNC_FOLDER "Disable use of virtual files sync folder even when available" OFF )

option(ENFORCE_SINGLE_ACCOUNT "Enforce use of a single account in desktop client" OFF)

option( DO_NOT_USE_PROXY "Do not use system wide proxy, instead always do a direct connection to server" OFF )

option( WIN_DISABLE_USERNAME_PREFILL "Do not prefill the Windows user name when creating a new account" OFF )

## Theming options
# Colores del CDE (Administración › Diseño, tema «OpenProject Navy Blue»): cabecera #05002C; naranja de «BIM» #FF741E.
set(NEXTCLOUD_BACKGROUND_COLOR "#05002C" CACHE STRING "Default Nextcloud background color")
set( APPLICATION_WIZARD_HEADER_BACKGROUND_COLOR ${NEXTCLOUD_BACKGROUND_COLOR} CACHE STRING "Hex color of the wizard header background")
set( APPLICATION_WIZARD_HEADER_TITLE_COLOR "#ffffff" CACHE STRING "Hex color of the text in the wizard header")
option( APPLICATION_WIZARD_USE_CUSTOM_LOGO "Use the logo from ':/client/theme/colored/wizard_logo.(png|svg)' else the default application icon is used" ON )

#
## Windows Shell Extensions & MSI - IMPORTANT: Generate new GUIDs for custom builds with "guidgen" or "uuidgen"
## (CM Desktop Connector: propios, generados el 2026-11-10; no reutilizar los de Nextcloud)
#
if(WIN32)
    # Context Menu
    set( WIN_SHELLEXT_CONTEXT_MENU_GUID      "{C4AF2288-99A8-49A4-AE8B-D025C09D1AB2}" )

    # Overlays
    set( WIN_SHELLEXT_OVERLAY_GUID_ERROR     "{BE367690-7550-4FB3-B620-970140948BA6}" )
    set( WIN_SHELLEXT_OVERLAY_GUID_OK        "{CB5EE3E9-4A18-4DEF-BD61-058818FD5C81}" )
    set( WIN_SHELLEXT_OVERLAY_GUID_OK_SHARED "{FAED0F5B-BA12-4D7F-B2ED-0440B233C01F}" )
    set( WIN_SHELLEXT_OVERLAY_GUID_SYNC      "{F415619F-A5E1-4F7E-BFD9-09F3CA98B574}" )
    set( WIN_SHELLEXT_OVERLAY_GUID_WARNING   "{287786A5-FD7D-4AC0-8F84-0641E17E2FA0}" )

    # MSI Upgrade Code (without brackets)
    set( WIN_MSI_UPGRADE_CODE                "9C16866B-FC77-4F39-8B37-83A0A600D244" )

    # Windows build options
    option( BUILD_WIN_MSI "Build MSI scripts and helper DLL" OFF )
    option( BUILD_WIN_TOOLS "Build Win32 migration tools" OFF )
endif()

if (APPLE AND CMAKE_OSX_DEPLOYMENT_TARGET VERSION_GREATER_EQUAL 11.0)
    option( BUILD_FILE_PROVIDER_MODULE "Build the macOS virtual files File Provider module" OFF )
endif()
