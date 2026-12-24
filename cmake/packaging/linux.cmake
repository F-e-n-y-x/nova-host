# linux specific packaging

install(DIRECTORY "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/assets/"
        DESTINATION "${SUNSHINE_ASSETS_DIR}")

# Nova display autopilot: plug-and-play Headless/Dual Display support.
# The default apps.json references `nova-display`, so it must land on PATH.
# configure_file bakes the real libdir into the launcher so it works on any
# layout (Debian multiarch, lib64, /app for flatpak) without guessing.
set(NOVA_DISPLAY_LIBDIR "${CMAKE_INSTALL_FULL_LIBDIR}")
configure_file("${CMAKE_SOURCE_DIR}/tools/display/nova-display"
        "${CMAKE_BINARY_DIR}/nova-display" @ONLY)
install(PROGRAMS "${CMAKE_BINARY_DIR}/nova-display"
        DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(DIRECTORY "${CMAKE_SOURCE_DIR}/tools/display/nova_display"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/nova-host"
        PATTERN "__pycache__" EXCLUDE)

# The privileged helper `nova-display setup` installs and puts behind a scoped
# sudoers rule. Without it in the package, the drm-debugfs provider finds no
# helper to install, quietly reports itself unavailable, and every packaged
# machine falls through to evdi — a kernel module, DKMS, and a Secure Boot
# enrolment — on hardware that needed none of it. It worked only when setup was
# run from a source tree, which is not how anybody installs this.
install(PROGRAMS "${CMAKE_SOURCE_DIR}/tools/display/helpers/nova-drm-vdd"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/nova-host/helpers")

# Desktop session on a Virtual display (wallpaper, icons, panel, menu; see src/display_follow.cpp).
install(PROGRAMS "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/nova-vd-session"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/nova-host")
install(TARGETS nova-seat LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}/nova-host")
# Root helper for one-click updates (see src/nova_update.h). Only usable through a sudoers rule the
# owner adds; without it the web UI shows the apt command to run instead.
install(PROGRAMS "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/nova-install-update"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/nova-host/helpers")

# Starts Nova and opens the web UI, for the app menu.
install(PROGRAMS "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/nova-open"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/nova-host/helpers")

# Opt-in polkit rule so /pcsleep can suspend without a password (see src/host_power.h).
install(PROGRAMS "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/nova-allow-suspend"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/nova-host")

# GE-Proton/umu launcher for Windows games (see src/nova_compat.h).
install(PROGRAMS "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/nova-proton-run"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/nova-host")

# Browser client sidecar (src/web_client.h): a pinned, patched moonlight-web-stream (GPL-3.0) and
# the gateway Nova runs in front of it. The Rust/Node build is separate (tools/nova-web-client/build.sh);
# pass its output directory as NOVA_WEB_CLIENT_DIST (-D or environment) to ship it in the package.
# Without it the package still works; the web UI says the browser client isn't included.
if(NOT NOVA_WEB_CLIENT_DIST AND DEFINED ENV{NOVA_WEB_CLIENT_DIST})
    set(NOVA_WEB_CLIENT_DIST "$ENV{NOVA_WEB_CLIENT_DIST}")
endif()
if(NOVA_WEB_CLIENT_DIST)
    foreach(_wc_file web-server streamer static VERSION LICENSE.moonlight-web-stream)
        if(NOT EXISTS "${NOVA_WEB_CLIENT_DIST}/${_wc_file}")
            message(FATAL_ERROR "NOVA_WEB_CLIENT_DIST=${NOVA_WEB_CLIENT_DIST} has no ${_wc_file}; run tools/nova-web-client/build.sh")
        endif()
    endforeach()
    set(_wc_dir "${CMAKE_INSTALL_LIBDIR}/nova-host/web-client")
    set(_wc_doc "${CMAKE_INSTALL_DATADIR}/doc/nova-host/moonlight-web-stream")
    install(PROGRAMS "${NOVA_WEB_CLIENT_DIST}/web-server" "${NOVA_WEB_CLIENT_DIST}/streamer"
            DESTINATION "${_wc_dir}")
    install(DIRECTORY "${NOVA_WEB_CLIENT_DIST}/static" DESTINATION "${_wc_dir}")
    install(FILES "${NOVA_WEB_CLIENT_DIST}/VERSION" DESTINATION "${_wc_dir}")
    install(FILES "${CMAKE_SOURCE_DIR}/tools/nova-web-client/gateway/nova_web_gateway.py"
            DESTINATION "${_wc_dir}/gateway")
    # Licence, exact upstream version and Nova's patches (the corresponding source is upstream's
    # tag plus these patches; see README.md there).
    file(GLOB _wc_patches "${CMAKE_SOURCE_DIR}/tools/nova-web-client/patches/*.patch")
    install(FILES "${NOVA_WEB_CLIENT_DIST}/LICENSE.moonlight-web-stream" "${NOVA_WEB_CLIENT_DIST}/VERSION"
            "${CMAKE_SOURCE_DIR}/tools/nova-web-client/README.md" ${_wc_patches}
            DESTINATION "${_wc_doc}")
    if(EXISTS "${NOVA_WEB_CLIENT_DIST}/THIRD-PARTY.txt")
        install(FILES "${NOVA_WEB_CLIENT_DIST}/THIRD-PARTY.txt" DESTINATION "${_wc_doc}")
    endif()
    message(STATUS "Browser client sidecar: ${NOVA_WEB_CLIENT_DIST}")
else()
    message(STATUS "Browser client sidecar: not included (set NOVA_WEB_CLIENT_DIST)")
endif()

# copy assets (excluding shaders) to build directory, for running without install
file(COPY "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/assets/"
        DESTINATION "${CMAKE_BINARY_DIR}/assets"
        PATTERN "shaders" EXCLUDE)
# use symbolic link for shaders directory
file(CREATE_LINK "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/assets/shaders"
        "${CMAKE_BINARY_DIR}/assets/shaders" COPY_ON_ERROR SYMBOLIC)

if(${SUNSHINE_BUILD_APPIMAGE} OR ${SUNSHINE_BUILD_FLATPAK})
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-sunshine.rules"
            DESTINATION "${SUNSHINE_ASSETS_DIR}/udev/rules.d")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-nova-host-vdd.rules"
            DESTINATION "${SUNSHINE_ASSETS_DIR}/udev/rules.d")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-nova-host-input.rules"
            DESTINATION "${SUNSHINE_ASSETS_DIR}/udev/rules.d")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/61-nova-host-vd-seat.rules"
            DESTINATION "${SUNSHINE_ASSETS_DIR}/udev/rules.d")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/81-nova-host-wol.rules"
            DESTINATION "${SUNSHINE_ASSETS_DIR}/udev/rules.d")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-sunshine.conf"
            DESTINATION "${SUNSHINE_ASSETS_DIR}/modules-load.d")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/app-${PROJECT_FQDN}.service"
            DESTINATION "${SUNSHINE_ASSETS_DIR}/systemd/user")
elseif(${SUNSHINE_BUILD_HOMEBREW})
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-sunshine.rules"
            DESTINATION "${CMAKE_INSTALL_LIBDIR}/udev/rules.d")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-nova-host-vdd.rules"
            DESTINATION "${CMAKE_INSTALL_LIBDIR}/udev/rules.d")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-nova-host-input.rules"
            DESTINATION "${CMAKE_INSTALL_LIBDIR}/udev/rules.d")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/61-nova-host-vd-seat.rules"
            DESTINATION "${CMAKE_INSTALL_LIBDIR}/udev/rules.d")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/81-nova-host-wol.rules"
            DESTINATION "${CMAKE_INSTALL_LIBDIR}/udev/rules.d")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-sunshine.conf"
            DESTINATION "${CMAKE_INSTALL_LIBDIR}/modules-load.d")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/app-${PROJECT_FQDN}.service"
            DESTINATION ".")
else()
    find_package(Systemd)
    find_package(Udev)

    if(UDEV_FOUND)
        set(SUNSHINE_UDEV_RULES_INSTALL_DIR "${UDEV_RULES_INSTALL_DIR}")
    else()
        set(SUNSHINE_UDEV_RULES_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/udev/rules.d")
        message(WARNING
                "Could not determine the host udev rules directory; "
                "installing Sunshine rules to ${SUNSHINE_UDEV_RULES_INSTALL_DIR}")
    endif()
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-sunshine.rules"
            DESTINATION "${SUNSHINE_UDEV_RULES_INSTALL_DIR}")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-nova-host-vdd.rules"
            DESTINATION "${SUNSHINE_UDEV_RULES_INSTALL_DIR}")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-nova-host-input.rules"
            DESTINATION "${SUNSHINE_UDEV_RULES_INSTALL_DIR}")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/61-nova-host-vd-seat.rules"
            DESTINATION "${SUNSHINE_UDEV_RULES_INSTALL_DIR}")
    install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/81-nova-host-wol.rules"
            DESTINATION "${SUNSHINE_UDEV_RULES_INSTALL_DIR}")
    if(SYSTEMD_FOUND)
        install(FILES "${CMAKE_CURRENT_BINARY_DIR}/app-${PROJECT_FQDN}.service"
                DESTINATION "${SYSTEMD_USER_UNIT_INSTALL_DIR}")
        install(FILES "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/60-sunshine.conf"
                DESTINATION "${SYSTEMD_MODULES_LOAD_DIR}")
    endif()
endif()

# The display name is "Nova"; the package, binary and service use the unique id `nova-host`
# because Debian's `nova-*` packages already belong to OpenStack.
set(CPACK_DEBIAN_PACKAGE_NAME "nova-host")
set(CPACK_RPM_PACKAGE_NAME "nova-host")

# RPM specific
set(CPACK_RPM_PACKAGE_LICENSE "GPLv3")

# DEB specific
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
if(DEFINED ENV{DEBIAN_PACKAGE_RELEASE})  # cmake-lint: disable=W0106
    set(CPACK_DEBIAN_PACKAGE_RELEASE "$ENV{DEBIAN_PACKAGE_RELEASE}")
endif()

# FreeBSD specific
set(CPACK_FREEBSD_PACKAGE_MAINTAINER "${CPACK_PACKAGE_VENDOR}")
set(CPACK_FREEBSD_PACKAGE_ORIGIN "misc/${CPACK_PACKAGE_NAME}")
set(CPACK_FREEBSD_PACKAGE_LICENSE "GPLv3")

# Post install
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA
        "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/postinst"
        "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/conffiles")
# Updates keep an admin's change to the autostart entry (deb: conffiles; rpm: %config below).
list(APPEND CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION /etc /etc/xdg /etc/xdg/autostart)
set(CPACK_RPM_POST_INSTALL_SCRIPT_FILE "${SUNSHINE_SOURCE_ASSETS_DIR}/linux/misc/postinst")

# FreeBSD post install/deinstall scripts
if(FREEBSD)
    # Note: CPack's FreeBSD generator does NOT natively support install/deinstall scripts
    # like CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA or CPACK_RPM_POST_INSTALL_SCRIPT_FILE.
    # This is a known limitation of the CPack FREEBSD generator.
    #
    # Workaround: Use CPACK_POST_BUILD_SCRIPTS to extract the generated .pkg file,
    # add the install/deinstall scripts, and repack the package. This ensures they are
    # recognized as package control scripts rather than installed files.
    set(CPACK_FREEBSD_PACKAGE_SCRIPTS
        "${SUNSHINE_SOURCE_ASSETS_DIR}/bsd/misc/+POST_INSTALL"
        "${SUNSHINE_SOURCE_ASSETS_DIR}/bsd/misc/+PRE_DEINSTALL"
    )
    list(APPEND CPACK_POST_BUILD_SCRIPTS "${CMAKE_MODULE_PATH}/packaging/freebsd_custom_cpack.cmake")
endif()

# Apply setcap for RPM
# https://github.com/coreos/rpm-ostree/discussions/5036#discussioncomment-10291071
#
# An rpm filelist entry is matched against the installed path, so it has to be
# absolute. SUNSHINE_EXECUTABLE_PATH is both: the packaging scripts pass an
# absolute /usr/bin/nova-host, while a plain `cmake` run defaults it to the bare
# name (prep/init.cmake) — which matches nothing, and silently applies the caps
# to no file at all. Normalise rather than assume either form.
if(IS_ABSOLUTE "${SUNSHINE_EXECUTABLE_PATH}")
    set(SUNSHINE_CAPS_FILE "${SUNSHINE_EXECUTABLE_PATH}")
else()
    set(SUNSHINE_CAPS_FILE "${CMAKE_INSTALL_FULL_BINDIR}/${SUNSHINE_EXECUTABLE_PATH}")
endif()
set(CPACK_RPM_USER_FILELIST
        "%caps(cap_sys_admin,cap_sys_nice+p) ${SUNSHINE_CAPS_FILE}"
        "%config(noreplace) /etc/xdg/autostart/${PROJECT_FQDN}.desktop")

# Dependencies
set(CPACK_DEB_COMPONENT_INSTALL ON)
set(CPACK_DEBIAN_PACKAGE_DEPENDS "\
            ${CPACK_DEB_PLATFORM_PACKAGE_DEPENDS} \
            debianutils, \
            libcap2, \
            libcap2-bin, \
            libcurl4, \
            libdrm2, \
            libgbm1, \
            libevdev2, \
            libnuma1, \
            libopus0, \
            libpulse0, \
            libva2, \
            libva-drm2, \
            libwayland-client0, \
            libx11-6, \
            miniupnpc, \
            openssl | libssl3, \
            acl, \
            ethtool, \
            xclip, \
            wl-clipboard, \
            openbox")
# The display autopilot's universal VDD fallback needs the evdi DKMS module and
# userspace library. Suggests, not Recommends: it is the last fallback, and when the
# module does not build (a Clang-built kernel, missing headers) apt ends the whole
# install with an error — Fedora's equivalents live in RPM Fusion,
# so on RPM `nova-display setup` remains the bootstrap path.
# The Virtual display desktop (nova-vd-session) uses Openbox, the tint2 panel, nemo-desktop icons,
# ImageMagick for the wallpaper and dbus-run-session for its private session bus; without them
# it degrades (no panel, no icons, a plain background) instead of failing. Openbox is a Depends:
# without a window manager games on the Virtual display get no focus or fullscreen handling.
# acl provides setfacl for 61-nova-host-vd-seat.rules (Virtual display mouse and keyboard).
# ethtool turns Wake-on-LAN on (81-nova-host-wol.rules, postinst); xclip (X11) and wl-clipboard (Wayland)
# sync the clipboard. Depends, so both work right after the install.
# labwc, xwayland and wlr-randr are the Virtual display on Intel and AMD graphics.
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "labwc, xwayland, wlr-randr, python3, tint2, x11-xserver-utils, imagemagick, dbus-daemon | dbus-bin | dbus")
set(CPACK_DEBIAN_PACKAGE_SUGGESTS "evdi-dkms, libevdi1, nemo")
set(CPACK_RPM_PACKAGE_REQUIRES "\
            ${CPACK_RPM_PLATFORM_PACKAGE_REQUIRES} \
            libcap >= 2.22, \
            libcurl >= 7.0, \
            libdrm >= 2.4.97, \
            libevdev >= 1.5.6, \
            libopusenc >= 0.2.1, \
            libva >= 2.14.0, \
            libwayland-client >= 1.20.0, \
            libX11 >= 1.7.3.1, \
            mesa-libgbm >= 25.0.7, \
            miniupnpc >= 2.2.4, \
            numactl-libs >= 2.0.14, \
            openssl >= 3.0.2, \
            pulseaudio-libs >= 10.0, \
            which >= 2.21, \
            acl, \
            ethtool, \
            xclip, \
            wl-clipboard, \
            openbox")
list(APPEND CPACK_FREEBSD_PACKAGE_DEPS
        audio/opus
        ftp/curl
        devel/libevdev
        multimedia/pipewire
        net/avahi
        net/miniupnpc
        security/openssl
        x11/libX11
)

if(NOT BOOST_USE_STATIC)
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "\
                ${CPACK_DEBIAN_PACKAGE_DEPENDS}, \
                libboost-filesystem${Boost_VERSION}, \
                libboost-locale${Boost_VERSION}, \
                libboost-log${Boost_VERSION}, \
                libboost-program-options${Boost_VERSION}")
    set(CPACK_RPM_PACKAGE_REQUIRES "\
                ${CPACK_RPM_PACKAGE_REQUIRES}, \
                boost-filesystem >= ${Boost_VERSION}, \
                boost-locale >= ${Boost_VERSION}, \
                boost-log >= ${Boost_VERSION}, \
                boost-program-options >= ${Boost_VERSION}")
    list(APPEND CPACK_FREEBSD_PACKAGE_DEPS
            devel/boost-libs
    )
endif()

# This should automatically figure out dependencies on packages
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# Nova, Nova and a distro `sunshine` are the same host under different names and bind the same
# ports; installing one must supersede the others, not run a second host. Conflicts + Replaces gives
# that clean takeover. No Provides: Nova installs /usr/bin/nova-host, so it must not claim to
# satisfy a `sunshine` or `nova` dependency.
set(CPACK_DEBIAN_PACKAGE_CONFLICTS "sunshine, zenith")
set(CPACK_DEBIAN_PACKAGE_REPLACES "sunshine, zenith")
set(CPACK_RPM_PACKAGE_CONFLICTS "sunshine, zenith")
set(CPACK_RPM_PACKAGE_OBSOLETES "zenith")
set(CPACK_RPM_PACKAGE_AUTOREQ ON)

# application icon
install(FILES "${CMAKE_SOURCE_DIR}/sunshine.svg"
        DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/icons/hicolor/scalable/apps"
        RENAME "${PROJECT_FQDN}.svg")

# tray icon
if(${SUNSHINE_TRAY} STREQUAL 1)
    # Icons used by the Qt tray backend are no longer installed to the hicolor icon theme,
    # because Qt6 will not allow icons not part of the theme... so we will use icons from our web directory instead

    if(SUNSHINE_TRAY_QT_VERSION EQUAL 6)
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "\
                    ${CPACK_DEBIAN_PACKAGE_DEPENDS}, \
                    libqt6widgets6, \
                    libqt6svg6"
        )
        set(CPACK_RPM_PACKAGE_REQUIRES "\
                    ${CPACK_RPM_PACKAGE_REQUIRES}, \
                    qt6-qtbase, \
                    qt6-qtsvg"
        )
        list(APPEND CPACK_FREEBSD_PACKAGE_DEPS
                devel/qt6-base
                graphics/qt6-svg
        )
    elseif(SUNSHINE_TRAY_QT_VERSION EQUAL 5)
        set(CPACK_DEBIAN_PACKAGE_DEPENDS "\
                    ${CPACK_DEBIAN_PACKAGE_DEPENDS}, \
                    libqt5widgets5, \
                    libqt5svg5"
        )
        set(CPACK_RPM_PACKAGE_REQUIRES "\
                    ${CPACK_RPM_PACKAGE_REQUIRES}, \
                    qt5-qtbase, \
                    qt5-qtsvg"
        )
        list(APPEND CPACK_FREEBSD_PACKAGE_DEPS
                x11-toolkits/qt5-widgets
                graphics/qt5-svg
        )
    else()
        message(FATAL_ERROR "Unsupported tray Qt version: ${SUNSHINE_TRAY_QT_VERSION}")
    endif()
endif()

# desktop file
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_FQDN}.desktop"
        DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
if(NOT ${SUNSHINE_BUILD_APPIMAGE} AND NOT ${SUNSHINE_BUILD_FLATPAK})
    if(NOT ${SUNSHINE_BUILD_HOMEBREW})
        # Starts the service on desktops without systemd's graphical-session.target (XFCE, LXQt, i3...).
        install(FILES "${CMAKE_SOURCE_DIR}/packaging/linux/${PROJECT_FQDN}.autostart.desktop"
                DESTINATION "/etc/xdg/autostart"
                RENAME "${PROJECT_FQDN}.desktop")
    endif()
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_FQDN}.terminal.desktop"
            DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
    if(${SUNSHINE_ENABLE_KWIN})
        install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_FQDN}.kwin.desktop"
                DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/applications")
    endif()
endif()

# metadata file
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_FQDN}.metainfo.xml"
        DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/metainfo")
