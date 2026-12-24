# Configuration

@admonition{ Host authority |:| @htmlonly
By providing the host authority (URI + port), you can easily open each configuration option in the config UI.
<br>
<script src="configuration.js"></script>
<strong>Host authority: </strong> <input type="text" id="host-authority" value="localhost:47990">
@endhtmlonly
}

Sunshine will work with the default settings for most users. In some cases you may want to configure Sunshine further.

The default location for the configuration file is listed below. You can use another location if you
choose, by passing in the full configuration file path as the first argument when you start Sunshine.

**Example**
```bash
sunshine ~/sunshine_config.conf
```

The default location of the `apps.json` is the same as the configuration file. You can use a custom
location by modifying the configuration file.

**Default Config Directory**

| OS      | Location                                        |
|---------|-------------------------------------------------|
| Docker  | @code{}/config@endcode                          |
| FreeBSD | @code{}~/.config/sunshine@endcode               |
| Linux   | @code{}~/.config/sunshine@endcode               |
| macOS   | @code{}~/.config/sunshine@endcode               |
| Windows | @code{}%ProgramFiles%\\Sunshine\\config@endcode |

Although it is recommended to use the configuration UI, it is possible manually configure Sunshine by
editing the `conf` file in a text editor. Use the examples as reference.

The web UI groups these settings into the sidebar categories documented below. Encoder categories are shown only when
supported on the current platform.

## General

### locale

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The locale used for Sunshine's user interface.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            en
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            locale = en
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="20">Choices</td>
        <td>bg</td>
        <td>Bulgarian</td>
    </tr>
    <tr>
        <td>cs</td>
        <td>Czech</td>
    </tr>
    <tr>
        <td>de</td>
        <td>German</td>
    </tr>
    <tr>
        <td>en</td>
        <td>English</td>
    </tr>
    <tr>
        <td>en_GB</td>
        <td>English (UK)</td>
    </tr>
    <tr>
        <td>en_US</td>
        <td>English (United States)</td>
    </tr>
    <tr>
        <td>es</td>
        <td>Spanish</td>
    </tr>
    <tr>
        <td>fr</td>
        <td>French</td>
    </tr>
    <tr>
        <td>it</td>
        <td>Italian</td>
    </tr>
    <tr>
        <td>ja</td>
        <td>Japanese</td>
    </tr>
    <tr>
        <td>ko</td>
        <td>Korean</td>
    </tr>
    <tr>
        <td>pl</td>
        <td>Polish</td>
    </tr>
    <tr>
        <td>pt</td>
        <td>Portuguese</td>
    </tr>
    <tr>
        <td>pt_BR</td>
        <td>Portuguese (Brazilian)</td>
    </tr>
    <tr>
        <td>ru</td>
        <td>Russian</td>
    </tr>
    <tr>
        <td>sv</td>
        <td>Swedish</td>
    </tr>
    <tr>
        <td>tr</td>
        <td>Turkish</td>
    </tr>
    <tr>
        <td>uk</td>
        <td>Ukranian</td>
    </tr>
    <tr>
        <td>zh</td>
        <td>Chinese (Simplified)</td>
    </tr>
    <tr>
        <td>zh_TW</td>
        <td>Chinese (Traditional)</td>
    </tr>
</table>

### sunshine_name

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The name displayed by Moonlight.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">PC hostname</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            sunshine_name = Sunshine
            @endcode</td>
    </tr>
</table>

### min_log_level

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The minimum log level printed to standard out.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            info
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            min_log_level = info
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="7">Choices</td>
        <td>verbose</td>
        <td>All logging message.
            @attention{This may negatively affect streaming performance.}</td>
    </tr>
    <tr>
        <td>debug</td>
        <td>Debug log messages and higher.
            @attention{This may negatively affect streaming performance.}</td>
    </tr>
    <tr>
        <td>info</td>
        <td>Informational log messages and higher.</td>
    </tr>
    <tr>
        <td>warning</td>
        <td>Warning log messages and higher.</td>
    </tr>
    <tr>
        <td>error</td>
        <td>Error log messages and higher.</td>
    </tr>
    <tr>
        <td>fatal</td>
        <td>Only fatal log messages.</td>
    </tr>
    <tr>
        <td>none</td>
        <td>No log messages.</td>
    </tr>
</table>

### global_prep_cmd

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            A list of commands to be run before/after all applications.
            If any of the prep-commands fail, starting the application is aborted.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            []
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            global_prep_cmd = [{"do":"nircmd.exe setdisplay 1280 720 32 144","elevated":true,"undo":"nircmd.exe setdisplay 2560 1440 32 144"}]
            @endcode</td>
    </tr>
</table>

### pcsleep_enabled

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Let paired devices put this PC to sleep (`GET /pcsleep`, as sent by Moonlight V+ and Nebula).
            Only devices with the "Sleep this PC" (`power`) permission may do it, and not while another
            device streams. Streams end cleanly first, then Nova asks systemd-logind to suspend.
            The system must allow the Nova user to suspend without a password; run
            `sudo /usr/share/nova-host/nova-allow-suspend` once if the health check says it can't.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            pcsleep_enabled = disabled
            @endcode</td>
    </tr>
</table>

### host_commands

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Commands that paired devices with the "Host commands" (`host_commands`) permission can run
            from their stream menu (`GET /supercmd?cmdId=<id>`), in every app. Each app can add its own
            in apps.json as `menu-cmd` with the same fields. A device only sends the id: the command line
            never comes from the device. Commands run as the Nova user without a shell (the line is split
            into arguments; write `sh -c '...'` for pipes or variables), are killed after `timeout`
            seconds (1-600, default 30), and their output is shown in the web UI.
            Fields: `id` (letters, digits, `-`, `_`; derived from the name when empty), `name`,
            `icon` (terminal, refresh, power, lock, volume, mic-off, monitor, gamepad, stop, play, folder,
            settings), `cmd`, `confirm` (ask before running), `timeout`.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            []
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            host_commands = [{"id":"restart-steam","name":"Restart Steam","icon":"refresh","cmd":"sh -c 'steam -shutdown; sleep 3; setsid steam &'","confirm":true,"timeout":20}]
            @endcode</td>
    </tr>
</table>

### notify_pre_releases

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Whether to be notified of new pre-release versions of Sunshine.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            notify_pre_releases = disabled
            @endcode</td>
    </tr>
</table>

### system_tray

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Show icon in system tray and display desktop notifications
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            system_tray = enabled
            @endcode</td>
    </tr>
</table>

### steamgriddb_api_key

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Optional [SteamGridDB](https://www.steamgriddb.com/profile/preferences/api) API key (Nova). When set, the
            game library scanner also offers SteamGridDB posters, heroes, logos and icons. Without it, artwork comes
            from Steam and from your launchers. The Web UI never shows the stored key; it shows `********` instead.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            steamgriddb_api_key = 0123456789abcdef0123456789abcdef
            @endcode</td>
    </tr>
</table>

### windows_launcher

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            How Nova starts Windows games it finds or you add (Nova). Games imported from Lutris always launch
            through Lutris.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            proton
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>proton</td>
        <td>Run the game with GE-Proton through umu-launcher, using Nova's `nova-proton-run` wrapper. Each game
            gets its own Wine prefix (`~/Games/nova/<game>` unless set), `GAMEID=umu-<steam app id>` so the game's
            Steam protonfixes apply, NTSYNC, DXVK-NVAPI on NVIDIA GPUs, GameMode when installed and a per-game shader
            cache in `~/.cache/nova/shaders/<game>`. Per-game options are read from the app's `nova-compat` object in
            apps.json: `prefix`, `proton_version` (`latest` or a GE-Proton release name) and `extra_env` (list of
            `KEY=VALUE`). FSR, the frame rate cap and MangoHud live in the app's performance profile
            (`nova-perf`, see below); older `nova-compat` `fsr`/`fps_cap`/`mangohud` values still apply until the
            profile is saved. Falls back to the old detection order when the wrapper is not installed.</td>
    </tr>
    <tr>
        <td>wine</td>
        <td>Run the game with the system `wine`.</td>
    </tr>
    <tr>
        <td>custom</td>
        <td>Use the [windows_exe_launcher](#windows_exe_launcher) command.</td>
    </tr>
</table>

Apps with a `nova-exe` path in apps.json are checked before launch: if that file is missing, the launch fails with
a message naming the file instead of streaming a desktop while the game silently exits.

#### Per-game performance profiles

Any app (native or Windows) can carry a `nova-perf` object in apps.json. Nova turns its launch settings into
environment variables on the game process when it launches it (nothing runs through gamescope), and applies its
stream settings to every stream of that game. Edit it in the web UI's app editor (Performance) or from Nebula's
Game settings (`/nova/v1/apps/<id>/profile`, needs the device's "Change game settings" permission). Without a
profile the global settings apply.

| Key | Values | Effect |
|---|---|---|
| `fps_cap` | 0 (off) – 1000 | `DXVK_FRAME_RATE` and `VKD3D_FRAME_RATE`; native games also get MangoHud's `fps_limit` (hidden overlay unless `mangohud` is on) |
| `fsr` | 0 (off), 1 (sharpest) – 5 | `WINE_FULLSCREEN_FSR=1` and `WINE_FULLSCREEN_FSR_STRENGTH`; works for Proton games running fullscreen below the display resolution |
| `vkbasalt` | `true`/`false` | `ENABLE_VKBASALT=1` with a per-game config in `~/.cache/nova/vkbasalt/<game>.conf` (contrast-adaptive sharpening) |
| `vkbasalt_cas` | 0 – 100 (default 50) | vkBasalt `casSharpness` |
| `mangohud` | `true`/`false` | `MANGOHUD=1` (your `MangoHud.conf` still applies) |
| `bitrate_kbps` | 0 (off), 500 – 800000 | Stream bitrate cap while this game runs: a device asking for more (at stream start or through `/bitrate`) gets this, and adaptive bitrate never climbs above it |
| `power` | `default`, `performance`, `balanced` | Streaming power mode for this game: `performance` raises GPU/CPU performance even when `power_mode` is off, `balanced` leaves power settings alone even when it is on, `default` follows `power_mode` |
| `gamepad` | `auto`, `xbox`, `ds5`, `ds4`, `switch` | Virtual controller this game gets, whatever pad the client has (beats the global [gamepad](#gamepad) setting). `auto` (or no key): see [gamepad](#gamepad). `ds5`/`ds4` also set `NOVA_PROTON_NATIVE_SONY=1`, so a Proton game sees the native PlayStation pad (button icons, gyro, touchpad) |

On a virtual display, which sets its own frame cap at the stream's rate, the lower of the two caps is used.

Steam games started through a `steam://` URL are launched by Steam, so these variables never reach them; set launch
options in Steam instead. Lutris games get them only when Lutris isn't already open. The variables replace any global
value from apps.json `env` for that game only.

### proton_auto_update

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Let umu-launcher download and use the newest GE-Proton release when a game starts. When disabled, or
            when the PC is offline, the newest GE-Proton already installed (Steam `compatibilitytools.d`, Lutris or
            umu) is used.
            @note{Applies to Linux only, with [windows_launcher](#windows_launcher) set to `proton`.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            proton_auto_update = disabled
            @endcode</td>
    </tr>
</table>

### metadata_steam

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Fetch game details (description, genres, developer, release date, screenshots, Metacritic score) from the Steam store for the game library (Nova). Games are matched by their Steam app id, or by title.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            metadata_steam = enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            metadata_steam = disabled
            @endcode</td>
    </tr>
</table>

### metadata_language

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Language of Steam store details (Nova), as the store's `l=` value, e.g. `english`, `german`, `french`, `schinese`, `japanese`. Letters only.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            metadata_language = english
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            metadata_language = german
            @endcode</td>
    </tr>
</table>

### metadata_auto_fetch

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Fetch game details and artwork automatically when games are imported and the first time a device opens a game (Nova). When disabled, details are only fetched when you choose "Refresh" in the Web UI.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            metadata_auto_fetch = enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            metadata_auto_fetch = disabled
            @endcode</td>
    </tr>
</table>

### metadata_ttl_days

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Days before cached game details are fetched again (Nova), from 1 to 365.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            metadata_ttl_days = 30
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            metadata_ttl_days = 7
            @endcode</td>
    </tr>
</table>

### art_source_priority

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Artwork sources for the game library, best first (Nova): `steam` (official store art), `steamgriddb` (needs `steamgriddb_api_key`), `lutris` (art Lutris already downloaded) and `igdb` (needs the IGDB credentials). Sources left out are not used. Images you upload are always kept.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            art_source_priority = steam,steamgriddb,lutris,igdb
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            art_source_priority = steamgriddb,steam,igdb
            @endcode</td>
    </tr>
</table>

### art_prefer_official

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Rank official Steam store artwork first, whatever `art_source_priority` says (Nova).
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            art_prefer_official = enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            art_prefer_official = disabled
            @endcode</td>
    </tr>
</table>

### art_steamgriddb_poster_style

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Only offer SteamGridDB posters in this style (Nova): `alternate`, `blurred`, `white_logo`, `material` or `no_logo`. Empty offers any style.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            art_steamgriddb_poster_style =
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            art_steamgriddb_poster_style = material
            @endcode</td>
    </tr>
</table>

### art_steamgriddb_hero_style

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Only offer SteamGridDB heroes (banners) in this style (Nova): `alternate`, `blurred` or `material`. Empty offers any style.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            art_steamgriddb_hero_style =
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            art_steamgriddb_hero_style = blurred
            @endcode</td>
    </tr>
</table>

### art_allow_animated

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Also offer animated SteamGridDB images (Nova). Most clients only show the first frame.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            art_allow_animated = disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            art_allow_animated = enabled
            @endcode</td>
    </tr>
</table>

### art_nsfw

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Also offer SteamGridDB images that are marked NSFW (Nova).
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            art_nsfw = disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            art_nsfw = enabled
            @endcode</td>
    </tr>
</table>

### art_humor

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Also offer SteamGridDB images that are marked as humor (Nova).
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            art_humor = disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            art_humor = enabled
            @endcode</td>
    </tr>
</table>

### igdb_client_id

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Client id of a [Twitch developer application](https://dev.twitch.tv/console/apps) (Nova). Together with `igdb_client_secret` it enables [IGDB](https://api-docs.igdb.com/) details and artwork for games that are not on Steam.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            igdb_client_id =
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            igdb_client_id = abcdefghijklmnopqrstuvwxyz0123
            @endcode</td>
    </tr>
</table>

### igdb_client_secret

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Client secret of the Twitch application used for IGDB (Nova). The Web UI never shows the stored secret; it shows `********` instead.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            igdb_client_secret =
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            igdb_client_secret = 0123456789abcdefghijklmnopqrst
            @endcode</td>
    </tr>
</table>

### steam_web_api_key

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Optional Steam Web API key (from steamcommunity.com/dev/apikey). With it Nova downloads the full list of
            Steam games to match titles the store search no longer returns (delisted or renamed games). Without it, the
            most-owned games from SteamSpy are used. The stored key is shown as ********.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            steam_web_api_key =
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            steam_web_api_key = 0123456789abcdefghijklmnopqrst
            @endcode</td>
    </tr>
</table>

### rawg_api_key

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Optional [RAWG](https://rawg.io/apidocs) API key (Nova), a fallback source of game details when Steam and IGDB have none. The Web UI never shows the stored key; it shows `********` instead.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            rawg_api_key =
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            rawg_api_key = 0123456789abcdef0123456789abcdef
            @endcode</td>
    </tr>
</table>

### windows_exe_launcher

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Command used to start Windows games when [windows_launcher](#windows_launcher) is `custom` (Nova).
            `{exe}` is replaced by the quoted path of the game's executable; without `{exe}` the path is appended.
            When empty, GE-Proton is used. On Windows hosts the executable is run directly. Prep commands are not
            added to imported games.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            windows_exe_launcher = umu-run {exe}
            @endcode</td>
    </tr>
</table>

### update_check

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Check the Nova release repository (`F-e-n-y-x/nova-host`) for a newer `nova-vX.Y.Z` release (Nova).
            The host does the check, not the browser, so a private repository works with
            [update_github_token](#update_github_token). The result is cached for 6 hours ("Check now" forces
            one at most once a minute) and the Overview shows a banner only when the release is strictly newer by
            semver; local builds such as `0.1.0-1d43d4a3-dirty` count as their `X.Y.Z`. Pre-releases count only
            with [notify_pre_releases](#notify_pre_releases).
            <br><br>
            **Install update** downloads the release's `.deb` to `~/.cache/nova-host/updates`, checks it against the
            SHA-256 published with the release (GitHub's asset `digest`, or a `<deb>.sha256` / `SHA256SUMS` asset;
            a release without one is not installed), checks that it is the `nova-host` package of that version,
            and installs it only while no device is streaming, then restarts Nova. The previous download is kept
            for rollback. Installing runs `sudo -n nova-install-update` (shipped in
            `/usr/lib/<arch>/nova-host/helpers/`); unless the owner added a sudoers rule for that one helper, the
            web UI shows the `apt-get` command to run instead.
            @warning{The sudoers rule lets any program running as your user install a `nova-host` package as root.
            Leave it out if you prefer to run the command yourself.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            update_check = enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            update_check = disabled
            @endcode</td>
    </tr>
</table>

### update_github_token

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            GitHub token used by [update_check](#update_check) (Nova). Create a fine-grained personal access token
            limited to the `F-e-n-y-x/nova-host` repository with **Contents: Read-only** and nothing else. It is sent
            only to `api.github.com` (libcurl drops it on the redirect to GitHub's download storage), is masked in
            the web UI, and lives in the config file with the other keys. Empty works only for a public repository.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            update_github_token =
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            update_github_token = github_pat_11AAAAAAA0123456789_abcdef
            @endcode</td>
    </tr>
</table>

## Input

### controller

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Whether to allow controller input from the client.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            controller = enabled
            @endcode</td>
    </tr>
</table>

### gamepad_driver

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Controls which virtual gamepad drivers Sunshine may use. The Web UI and startup notification continue to
            request a choice while this option is not set. If Sunshine detects an active Virtual HID Driver license,
            it automatically sets this option to `all` when it is missing.
            @warning{ViGEmBus has limited gamepad features, supports only Xbox 360 and DualShock 4 emulation, and has
            reached end of life. Selecting `vigembus` also suppresses Virtual HID Driver startup notifications.}
            @note{This option applies only to Windows.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            not set
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            gamepad_driver = all
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>all</td>
        <td>Prefer Virtual HID Driver when it is available and licensed, with ViGEmBus as a limited fallback.</td>
    </tr>
    <tr>
        <td>virtualhid</td>
        <td>Use only Virtual HID Driver. An active paid license is required; ViGEmBus fallback is disabled.</td>
    </tr>
    <tr>
        <td>vigembus</td>
        <td>Use only ViGEmBus for gamepads and hide Virtual HID Driver status and licensing details.</td>
    </tr>
</table>

### gamepad

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The type of gamepad to emulate on the host.
            <br>
            <br>
            Nova: with `auto`, a game Nova starts itself (a Proton, Lutris or command app) gets an
            Xbox 360 controller, whatever pad the client has. Every game reads it through XInput,
            while a virtual PlayStation pad is invisible to many Windows games under Proton: GTA V's
            protonfix, for example, turns Wine's hidraw path off, so a DualSense never reaches XInput.
            A game's own controller type (app editor, Performance, or `gamepad` in its
            [nova-perf](#per-game-performance-profiles) profile) overrides both this and `auto`.
            Steam games (`steam://`) and the desktop keep the choice from the client's pad below,
            since Steam Input serves PlayStation pads (and their gyro) to every game.
            <br>
            <br>
            Virtual devices are named "Nova …" (for example "Nova PS5 Controller"); their USB vendor
            and product IDs are the real controller's, so drivers, SDL and games recognize them.
            @note{This option applies to FreeBSD, Linux, and Windows.}
            @note{When gamepad_driver is `vigembus` on Windows, only auto, x360, and ds4 are available.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            auto
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            gamepad = auto
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="7">Choices</td>
        <td>generic</td>
        <td>Generic HID gamepad</td>
    </tr>
    <tr>
        <td>ds4</td>
        <td>DualShock 4 controller (PS4)</td>
    </tr>
    <tr>
        <td>ds5</td>
        <td>DualShock 5 controller (PS5)</td>
    </tr>
    <tr>
        <td>switch</td>
        <td>Switch Pro controller</td>
    </tr>
    <tr>
        <td>x360</td>
        <td>Xbox 360 controller</td>
    </tr>
    <tr>
        <td>xone</td>
        <td>Xbox One controller</td>
    </tr>
    <tr>
        <td>xseries</td>
        <td>Xbox Series controller</td>
    </tr>
</table>

### ds4_back_as_touchpad_click

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Allow Select/Back inputs to also trigger a PlayStation-style gamepad touchpad click. Useful
            for clients looking to emulate touchpad click on XInput devices.
            @hint{Applies to ds4, ds5, and automatically selected PlayStation-style gamepads.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            ds4_back_as_touchpad_click = enabled
            @endcode</td>
    </tr>
</table>

### gamepad_motion_profile

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Nova: which virtual controller to build when a client gamepad reports a gyroscope or
            accelerometer (its own, or the phone's when Nebula uses the phone as gyro source).
            DualSense and DualShock 4 carry motion to Steam Input and SDL games; the Xbox profiles
            have no motion sensors. When the virtual controller has motion sensors, Nova asks the
            client to start sending gyro and accelerometer samples (100 Hz) and forwards them.
            <br>
            <br>
            This check runs before the client-reported controller type, so an Xbox-style pad with
            gyro gets a DualSense. Pads without motion keep the usual choice.
            <br>
            <br>
            Games Nova starts itself get an Xbox controller instead (see [gamepad](#gamepad)), so
            for gyro in such a game set its controller type to PlayStation in the app editor. Nova
            asks a motion-capable client pad for motion as soon as it is announced, so turning the
            pad or phone (at least 45°/s) creates the virtual pad like a button press does.
            <br>
            <br>
            Windows games run through Nova's GE-Proton launcher otherwise see PlayStation pads as
            XInput controllers (`nova-proton-run` sets `PROTON_SONY_HIDRAW_XINPUT=1`). That doesn't
            help games whose protonfix turns Wine's hidraw path off (GTA V). A game set to
            PlayStation gets `NOVA_PROTON_NATIVE_SONY=1`, keeping the native DualSense.
            @hint{Only applies when gamepad is set to auto. Linux uses uhid and the kernel's
            hid-playstation driver; the motion sensors show up as a separate
            "... Motion Sensors" event device.}
        </td>
    </tr>
    <tr>
        <td rowspan="4">Choices</td>
        <td>auto</td>
        <td>DualSense when the client gamepad has motion sensors.</td>
    </tr>
    <tr>
        <td>ds5</td>
        <td>DualSense when the client gamepad has motion sensors (same as auto).</td>
    </tr>
    <tr>
        <td>ds4</td>
        <td>DualShock 4 when the client gamepad has motion sensors.</td>
    </tr>
    <tr>
        <td>off</td>
        <td>Choose by the client-reported type only (then motion_as_ds4 applies to pads of unknown type).</td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}auto@endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            gamepad_motion_profile = ds4
            @endcode</td>
    </tr>
</table>

### motion_as_ds4

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            If a client reports that a connected gamepad has motion sensor support, emulate it on the
            host as a PlayStation-style controller.
            <br>
            <br>
            When disabled, motion sensors will not be taken into account during gamepad type selection.
            @hint{Only applies when gamepad is set to auto.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            motion_as_ds4 = enabled
            @endcode</td>
    </tr>
</table>

### touchpad_as_ds4

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            If a client reports that a connected gamepad has a touchpad, emulate it on the host as a
            PlayStation-style controller.
            <br>
            <br>
            When disabled, touchpad presence will not be taken into account during gamepad type selection.
            @hint{Only applies when gamepad is set to auto.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            touchpad_as_ds4 = enabled
            @endcode</td>
    </tr>
</table>

### virtualhid_randomize_mac

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Randomize the MAC address for PlayStation-style virtual controllers created by libvirtualhid.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            virtualhid_randomize_mac = enabled
            @endcode</td>
    </tr>
</table>

### back_button_timeout

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            If the Back/Select button is held down for the specified number of milliseconds,
            a Home/Guide button press is emulated.
            @tip{If back_button_timeout < 0, then the Home/Guide button will not be emulated.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            -1
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            back_button_timeout = 2000
            @endcode</td>
    </tr>
</table>

### keyboard

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Whether to allow keyboard input from the client.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            keyboard = enabled
            @endcode</td>
    </tr>
</table>

### key_repeat_delay

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The initial delay, in milliseconds, before repeating keys. Controls how fast keys will
            repeat themselves.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            500
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            key_repeat_delay = 500
            @endcode</td>
    </tr>
</table>

### key_repeat_frequency

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            How often keys repeat every second.
            @tip{This configurable option supports decimals.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            24.9
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            key_repeat_frequency = 24.9
            @endcode</td>
    </tr>
</table>

### always_send_scancodes

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Sending scancodes enhances compatibility with games and apps but may result in incorrect keyboard input
            from certain clients that aren't using a US English keyboard layout.
            <br>
            <br>
            Enable if keyboard input is not working at all in certain applications.
            <br>
            <br>
            Disable if keys on the client are generating the wrong input on the host.
            @caution{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            always_send_scancodes = enabled
            @endcode</td>
    </tr>
</table>

### key_rightalt_to_key_win

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">It may be possible that you cannot send the Windows Key from Moonlight directly. In those cases it may be useful to
            make Sunshine think the Right Alt key is the Windows key.
            </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            key_rightalt_to_key_win = enabled
            @endcode</td>
    </tr>
</table>

### mouse

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Whether to allow mouse input from the client.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            mouse = enabled
            @endcode</td>
    </tr>
</table>

### high_resolution_scrolling

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            When enabled, Sunshine will pass through high resolution scroll events from Moonlight clients.
            <br>
            This can be useful to disable for older applications that scroll too fast with high resolution scroll
            events.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            high_resolution_scrolling = enabled
            @endcode</td>
    </tr>
</table>

### native_pen_touch

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            When enabled, Sunshine will pass through native pen/touch events from Moonlight clients.
            <br>
            This can be useful to disable for older applications without native pen/touch support.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            native_pen_touch = enabled
            @endcode</td>
    </tr>
</table>

### clipboard_sync

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Share the clipboard with capable Moonlight clients (VoidLink and other
            Sunshine-Foundation-family apps) in both directions: text and images.
            Large payloads move over the paired HTTPS connection.
            @note{Currently active on Linux hosts with wl-clipboard (Wayland,
            compositor must support wlr-data-control — KDE and wlroots do) or
            xclip (X11) installed.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            clipboard_sync = disabled
            @endcode</td>
    </tr>
</table>

### local_cursor

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Offer the local cursor (control message 21) to clients that support it (Nebula,
            Moonlight V+). The client draws the mouse pointer itself, so it responds at once
            instead of one stream delay later. Nova sends the pointer's shape, hotspot and
            visibility and leaves the pointer out of the captured video while such a client is
            connected, so there is never a second pointer. The shape is read, never changed,
            through XFixes on the X display being streamed: the Virtual display's own X server
            (`:N`) or the desktop (`$DISPLAY`) in Mirror mode.
            @note{Linux X11 only. If the pointer can't be read, the video keeps drawing it.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            local_cursor = disabled
            @endcode</td>
    </tr>
</table>

### remote_text_context

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Tell clients that support it (Nebula, Moonlight V+; control message 24) when a text
            field on the PC takes keyboard focus after the client tapped or clicked it, so the
            client opens its keyboard, and again when the field loses focus so it closes.
            Focus is read, never changed, through AT-SPI: the element's role, state and on-screen
            position, and the caret position (not for password fields). Field contents are never
            read. Focus changes made at the PC itself, or by an app on its own, are not sent.
            Works on the desktop (Mirror) and on the Virtual display. With
            `virtual_display_session = desktop`, the Virtual display's session keeps accessibility
            on for its own apps (on its private D-Bus only); on the desktop, GTK apps report focus
            by default and Qt, Firefox and Chrome only when accessibility is turned on there.
            @note{Linux only. Requires the mouse to be enabled. Games rarely expose text fields.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            remote_text_context = disabled
            @endcode</td>
    </tr>
</table>

### keybindings

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Sometimes it may be useful to map keybindings. Wayland won't allow clients to capture the Win Key
            for example.
            @tip{See [virtual key codes](https://docs.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes)}
            @hint{keybindings needs to have a multiple of two elements.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            [
              0x10, 0xA0,
              0x11, 0xA2,
              0x12, 0xA4
            ]
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            keybindings = [
              0x10, 0xA0,
              0x11, 0xA2,
              0x12, 0xA4,
              0x4A, 0x4B
            ]
            @endcode</td>
    </tr>
</table>

## Audio/Video

### audio_sink

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The name of the audio sink used for audio loopback.
            @tip{To find the name of the audio sink follow these instructions.
            <br>
            <br>
            **FreeBSD/Linux + pulseaudio:**
            <br>
            @code{}
            pacmd list-sinks | grep "name:"
            @endcode
            <br>
            <br>
            **FreeBSD/Linux + pipewire:**
            <br>
            @code{}
            pactl info | grep Source
            # in some causes you'd need to use the `Sink` device, if `Source` doesn't work, so try:
            pactl info | grep Sink
            @endcode
            <br>
            <br>
            **macOS:**
            <br>
            Sunshine can only access microphones on macOS due to system limitations.
            To stream system audio use
            [Soundflower](https://github.com/mattingalls/Soundflower) or
            [BlackHole](https://github.com/ExistentialAudio/BlackHole).
            <br>
            <br>
            **Windows:**
            <br>
            Enter the following command in command prompt or PowerShell.
            @code{}
            %ProgramFiles%\Sunshine\tools\audio-info.exe
            @endcode
            If you have multiple audio devices with identical names, use the Device ID instead.
            }
            @attention{If you want to mute the host speakers, use
            [virtual_sink](#virtual_sink) instead.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">Sunshine will select the default audio device.</td>
    </tr>
    <tr>
        <td>Example (FreeBSD/Linux)</td>
        <td colspan="2">@code{}
            audio_sink = alsa_output.pci-0000_09_00.3.analog-stereo
            @endcode</td>
    </tr>
    <tr>
        <td>Example (macOS)</td>
        <td colspan="2">@code{}
            audio_sink = BlackHole 2ch
            @endcode</td>
    </tr>
    <tr>
        <td>Example (Windows)</td>
        <td colspan="2">@code{}
            audio_sink = Speakers (High Definition Audio Device)
            @endcode</td>
    </tr>
</table>

### virtual_sink

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The audio device that's virtual, like Steam Streaming Speakers. This allows Sunshine to stream audio,
            while muting the speakers.
            @tip{See [audio_sink](#audio_sink)!}
            @tip{These are some options for virtual sound devices.
            * Stream Streaming Speakers (Linux, macOS, Windows)
              * Steam must be installed.
              * Enable [install_steam_audio_drivers](#install_steam_audio_drivers)
                or use Steam Remote Play at least once to install the drivers.
            * [Virtual Audio Cable](https://vb-audio.com/Cable) (macOS, Windows)
            }
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">n/a</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            virtual_sink = Steam Streaming Speakers
            @endcode</td>
    </tr>
</table>

### stream_audio

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Whether to stream audio or not. Disabling this can be useful for streaming headless displays as second monitors.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            stream_audio = disabled
            @endcode</td>
    </tr>
</table>

### install_steam_audio_drivers

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Installs the Steam Streaming Speakers driver (if Steam is installed) to support surround sound and muting
            host audio.
            @note{This option is only supported on Windows.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            install_steam_audio_drivers = enabled
            @endcode</td>
    </tr>
</table>

### adapter_name

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Select the video card you want to stream.
            @tip{To find the appropriate values follow these instructions.
            <br>
            <br>
            **FreeBSD/Linux + VA-API:**
            <br>
            Unlike with *amdvce* and *nvenc*, it doesn't matter if video encoding is done on a different GPU.
            @code{}
            ls /dev/dri/renderD*  # to find all devices capable of VAAPI
            # replace ``renderD129`` with the device from above to list the name and capabilities of the device
            vainfo --display drm --device /dev/dri/renderD129 | \
              grep -E "((VAProfileH264High|VAProfileHEVCMain|VAProfileHEVCMain10).*VAEntrypointEncSlice)|Driver version"
            @endcode
            To be supported by Sunshine, it needs to have at the very minimum:
            `VAProfileH264High   : VAEntrypointEncSlice`
            <br>
            <br>
            **Windows:**
            <br>
            Enter the following command in command prompt or PowerShell.
            @code{}
            %ProgramFiles%\Sunshine\tools\dxgi-info.exe
            @endcode
            For hybrid graphics systems, DXGI reports the outputs are connected to whichever graphics
            adapter that the application is configured to use, so it's not a reliable indicator of how the
            display is physically connected.
            }
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">Sunshine will select the default video card.</td>
    </tr>
    <tr>
        <td>Example (FreeBSD/Linux)</td>
        <td colspan="2">@code{}
            adapter_name = /dev/dri/renderD128
            @endcode</td>
    </tr>
    <tr>
        <td>Example (Windows)</td>
        <td colspan="2">@code{}
            adapter_name = Radeon RX 580 Series
            @endcode</td>
    </tr>
</table>

### output_name

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Select the display number you want to stream.
            @tip{To find the appropriate values follow these instructions.
            <br>
            <br>
            **FreeBSD/Linux:**
            <br>
            During Sunshine startup, you should see the list of detected displays:
            @code{}
            Info: Detecting displays
            Info: Detected display: DVI-D-0 (id: 0) connected: false
            Info: Detected display: HDMI-0 (id: 1) connected: true
            Info: Detected display: DP-0 (id: 2) connected: true
            Info: Detected display: DP-1 (id: 3) connected: false
            Info: Detected display: DVI-D-1 (id: 4) connected: false
            @endcode
            It is recommended to use the stable display connector name (text right before the parenthesis, e.g. DP-0) for this value.
            For wlgrab/x11grab and kmsgrab the numeric id value can also be used.
            <br>
            <br>
            **macOS:**
            <br>
            During Sunshine startup, you should see the list of detected displays:
            @code{}
            Info: Detecting displays
            Info: Detected display: Monitor-0 (id: 3) connected: true
            Info: Detected display: Monitor-1 (id: 2) connected: true
            @endcode
            You need to use the id value inside the parenthesis, e.g. `3`.
            <br>
            <br>
            **Windows:**
            <br>
            During Sunshine startup, you should see the list of detected displays:
            @code{}
            Info: Currently available display devices:
            [
              {
                "device_id": "{64243705-4020-5895-b923-adc862c3457e}",
                "display_name": "",
                "friendly_name": "IDD HDR",
                "info": null
              },
              {
                "device_id": "{77f67f3e-754f-5d31-af64-ee037e18100a}",
                "display_name": "",
                "friendly_name": "SunshineHDR",
                "info": null
              },
              {
                "device_id": "{daeac860-f4db-5208-b1f5-cf59444fb768}",
                "display_name": "\\\\.\\DISPLAY1",
                "friendly_name": "ROG PG279Q",
                "info": {
                  "hdr_state": null,
                  "origin_point": {
                    "x": 0,
                    "y": 0
                  },
                  "primary": true,
                  "refresh_rate": {
                    "type": "rational",
                    "value": {
                      "denominator": 1000,
                      "numerator": 119998
                    }
                  },
                  "resolution": {
                    "height": 1440,
                    "width": 2560
                  },
                  "resolution_scale": {
                    "type": "rational",
                    "value": {
                      "denominator": 100,
                      "numerator": 100
                    }
                  }
                }
              }
            ]
            @endcode
            You need to use the `device_id` value.
            }
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">Sunshine will select the default display.</td>
    </tr>
    <tr>
        <td>Example (FreeBSD/Linux)</td>
        <td colspan="2">@code{}
            output_name = 0
            @endcode</td>
    </tr>
    <tr>
        <td>Example (macOS)</td>
        <td colspan="2">@code{}
            output_name = 3
            @endcode</td>
    </tr>
    <tr>
        <td>Example (Windows)</td>
        <td colspan="2">@code{}
            output_name = {daeac860-f4db-5208-b1f5-cf59444fb768}
            @endcode</td>
    </tr>
</table>

### dd_configuration_option

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Perform mandatory verification and additional configuration for the display device.
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            ensure_only_display
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            dd_configuration_option = ensure_only_display
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="5">Choices</td>
        <td>disabled</td>
        <td>Perform no additional configuration (disables all `dd_` configuration options).</td>
    </tr>
    <tr>
        <td>verify_only</td>
        <td>Verify that display is active only (this is a mandatory step without any extra steps to verify display state).</td>
    </tr>
    <tr>
        <td>ensure_active</td>
        <td>Activate the display if it's currently inactive.</td>
    </tr>
    <tr>
        <td>ensure_primary</td>
        <td>Activate the display if it's currently inactive and make it primary.</td>
    </tr>
    <tr>
        <td>ensure_only_display</td>
        <td>Activate the display if it's currently inactive and disable all others.</td>
    </tr>
</table>

### dd_resolution_option

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Perform additional resolution configuration for the display device.
            @note{"Optimize game settings" must be enabled in Moonlight for this option to work.}
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}auto@endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            dd_resolution_option = manual
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>disabled</td>
        <td>Perform no additional configuration.</td>
    </tr>
    <tr>
        <td>auto</td>
        <td>Change resolution to the requested resolution from the client.</td>
    </tr>
    <tr>
        <td>manual</td>
        <td>Change resolution to the user specified one (set via [dd_manual_resolution](#dd_manual_resolution)).</td>
    </tr>
</table>

### dd_manual_resolution

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Specify manual resolution to be used.
            @note{[dd_resolution_option](#dd_resolution_option) must be set to `manual`}
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">n/a</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            dd_manual_resolution = 1920x1080
            @endcode</td>
    </tr>
</table>

### dd_refresh_rate_option

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Perform additional refresh rate configuration for the display device.
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}auto@endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            dd_refresh_rate_option = manual
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>disabled</td>
        <td>Perform no additional configuration.</td>
    </tr>
    <tr>
        <td>auto</td>
        <td>Change refresh rate to the requested FPS value from the client.</td>
    </tr>
    <tr>
        <td>manual</td>
        <td>Change refresh rate to the user specified one (set via [dd_manual_refresh_rate](#dd_manual_refresh_rate)).</td>
    </tr>
</table>

### dd_manual_refresh_rate

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Specify manual refresh rate to be used.
            @note{[dd_refresh_rate_option](#dd_refresh_rate_option) must be set to `manual`}
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">n/a</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            dd_manual_resolution = 120
            dd_manual_resolution = 59.95
            @endcode</td>
    </tr>
</table>

### dd_hdr_option

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Perform additional HDR configuration for the display device.
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}auto@endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            dd_hdr_option = disabled
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="2">Choices</td>
        <td>disabled</td>
        <td>Perform no additional configuration.</td>
    </tr>
    <tr>
        <td>auto</td>
        <td>Change HDR to the requested state from the client if the display supports it.</td>
    </tr>
</table>

### dd_wa_hdr_toggle_delay

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            When using virtual display device (VDD) for streaming, it might incorrectly display HDR color. Sunshine can try to mitigate this issue, by turning HDR off and then on again.<br>
            If the value is set to 0, the workaround is disabled (default). If the value is between 0 and 3000 milliseconds, Sunshine will turn off HDR, wait for the specified amount of time and then turn HDR on again. The recommended delay time is around 500 milliseconds in most cases.<br>
            DO NOT use this workaround unless you actually have issues with HDR as it directly impacts stream start time!
            @note{This option works independently of [dd_hdr_option](#dd_hdr_option)}
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            0
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            dd_wa_hdr_toggle_delay = 500
            @endcode</td>
    </tr>
</table>

### dd_config_revert_delay

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Additional delay in milliseconds to wait before reverting configuration when the app has been closed or the last session terminated.
            Main purpose is to provide a smoother transition when quickly switching between apps.
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}3000@endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            dd_config_revert_delay = 1500
            @endcode</td>
    </tr>
</table>


### dd_config_revert_on_disconnect

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            When enabled, display configuration is reverted upon disconnect of all clients instead of app close or last session termination.
            This can be useful for returning to physical usage of the host machine without closing the active app.
            @warning{Some applications may not function properly when display configuration is changed while active.}
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}disabled@endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            dd_config_revert_on_disconnect = enabled
            @endcode</td>
    </tr>
</table>

### dd_mode_remapping

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Remap the requested resolution and FPS to another display mode.<br>
            Depending on the [dd_resolution_option](#dd_resolution_option) and
            [dd_refresh_rate_option](#dd_refresh_rate_option) values, the following mapping
            groups are available:
            <ul>
                <li>`mixed` - both options are set to `auto`.</li>
                <li>
                  `resolution_only` - only [dd_resolution_option](#dd_resolution_option) is set to `auto`.
                </li>
                <li>
                  `refresh_rate_only` - only [dd_refresh_rate_option](#dd_refresh_rate_option) is set to `auto`.
                </li>
            </ul>
            For each of those groups, a list of fields can be configured to perform remapping:
            <ul>
                <li>
                  `requested_resolution` - resolution that needs to be matched in order to use this remapping entry.
                </li>
                <li>`requested_fps` - FPS that needs to be matched in order to use this remapping entry.</li>
                <li>`final_resolution` - resolution value to be used if the entry was matched.</li>
                <li>`final_refresh_rate` - refresh rate value to be used if the entry was matched.</li>
            </ul>
            If `requested_*` field is left empty, it will match <b>everything</b>.<br>
            If `final_*` field is left empty, the original value will not be remapped and either a requested, manual
            or current value is used. However, at least one `final_*` must be set, otherwise the entry is considered
            invalid.<br>
            @note{"Optimize game settings" must be enabled on client side for ANY entry with `resolution`
            field to be considered.}
            @note{First entry to be matched in the list is the one that will be used.}
            @tip{`requested_resolution` and `final_resolution` can be omitted for `refresh_rate_only` group.}
            @tip{`requested_fps` and `final_refresh_rate` can be omitted for `resolution_only` group.}
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            dd_mode_remapping = {
              "mixed": [],
              "resolution_only": [],
              "refresh_rate_only": []
            }
            @endcode
        </td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            dd_mode_remapping = {
              "mixed": [
                {
                  "requested_fps": "60",
                  "final_refresh_rate": "119.95",
                  "requested_resolution": "1920x1080",
                  "final_resolution": "2560x1440"
                },
                {
                  "requested_fps": "60",
                  "final_refresh_rate": "120",
                  "requested_resolution": "",
                  "final_resolution": ""
                }
              ],
              "resolution_only": [
                {
                  "requested_resolution": "1920x1080",
                  "final_resolution": "2560x1440"
                }
              ],
              "refresh_rate_only": [
                {
                  "requested_fps": "60",
                  "final_refresh_rate": "119.95"
                }
              ]
            }@endcode
        </td>
    </tr>
</table>

### max_bitrate

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The maximum bitrate (in Kbps) that Sunshine will encode the stream at. If set to 0, it will always use the bitrate requested by Moonlight.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            0
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            max_bitrate = 5000
            @endcode</td>
    </tr>
</table>

### minimum_fps_target

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Sunshine tries to save bandwidth when content on screen is static or a low framerate. Because many clients expect a constant stream of video frames, a certain amount of duplicate frames are sent when this happens. This setting controls the lowest effective framerate a stream can reach. On a still screen Nova only captures and converts a new picture when something changes (and four times a second to be safe); the frames in between are cheap repeats.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            0
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>0</td>
        <td>Use half the stream's FPS as the minimum target.</td>
    </tr>
    <tr>
        <td>1-1000</td>
        <td>Specify your own value. The real minimum may differ from this value.</td>
    </tr>
</table>

### max_fps_target

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The highest framerate Nova streams at, regardless of what the client requests (Nova).
            Use it to fix uneven frame pacing when the host framerate is not a whole multiple of the client's
            display refresh, e.g. 75 FPS into a 60 Hz display. A clean multiple (120 FPS into 60 Hz) is usually
            better than capping.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            0
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            max_fps_target = 60
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="2">Choices</td>
        <td>0</td>
        <td>No cap; always honour the client's requested framerate.</td>
    </tr>
    <tr>
        <td>1-1000</td>
        <td>Clamp the client's requested framerate to this value.</td>
    </tr>
</table>

### power_mode

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Streaming power mode (Nova). On the first device connecting, apply the options below; after the last
            device disconnects, put everything back. The previous GPU and CPU values are kept in
            `power_mode.active` in the state directory so a crash is undone at the next start.
            Off by default: on a GPU that already boosts under an encode load it may make no measurable difference.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            power_mode = disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            power_mode = enabled
            @endcode</td>
    </tr>
</table>

### power_mode_gpu

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            With [power_mode](#power_mode), set NVIDIA PowerMizer to "prefer maximum performance"
            (`nvidia-settings -c :0 -a [gpu:0]/GpuPowerMizerMode=1`) and restore the previous mode afterwards.
            Skipped when nvidia-settings is missing or the mode is already 1.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            power_mode_gpu = enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            power_mode_gpu = disabled
            @endcode</td>
    </tr>
</table>

### power_mode_cpu

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            With [power_mode](#power_mode), select the `performance` profile through power-profiles-daemon
            (`powerprofilesctl`) or `latency-performance` through tuned, and restore the previous profile
            afterwards. Without either daemon the cpufreq governor is only read and logged: changing it needs root,
            so set it yourself (for example `sudo cpupower frequency-set -g performance`).
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            power_mode_cpu = enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            power_mode_cpu = disabled
            @endcode</td>
    </tr>
</table>

### power_mode_inhibit

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            With [power_mode](#power_mode), hold a logind `sleep:idle` inhibitor and an
            `org.freedesktop.ScreenSaver` inhibit (GNOME, Cinnamon, KDE, Xfce) while streaming. Both are released
            by the system if Nova stops.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            power_mode_inhibit = enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            power_mode_inhibit = disabled
            @endcode</td>
    </tr>
</table>

### abr_enabled

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Adaptive bitrate for clients that ask for it (Nova; the `/api/abr` protocol of
            Sunshine-Foundation, used by Nebula and Moonlight V+). While a device streams, it reports packet
            loss and latency about once a second and Nova lowers or raises the stream bitrate below the bitrate
            the device streams at (its slider, a per-game bitrate, or a later manual change), which is the cap;
            never above `max_bitrate` or the running game's `bitrate_kbps` cap (its performance profile).
            Decisions are rule-based: heavy loss drops at once,
            sustained loss or a rising round-trip time drops in small steps, and the bitrate climbs back only
            after the link has stayed clean for a while, more slowly near the bitrate that last caused loss.
            The live bitrate change keeps the encoder running (no new keyframe with NVENC).
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            abr_enabled = disabled
            @endcode</td>
    </tr>
</table>

### abr_min_bitrate

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The lowest bitrate in Kbps adaptive bitrate may choose (Nova). A device's own minimum is raised to
            this value. 0 uses the floor of the device's mode (2000-5000 Kbps).
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            0
            @endcode</td>
    </tr>
    <tr>
        <td>Range</td>
        <td colspan="2">0-800000</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            abr_min_bitrate = 8000
            @endcode</td>
    </tr>
</table>

## Network

### upnp

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Sunshine will attempt to open ports for streaming over the internet.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            upnp = enabled
            @endcode</td>
    </tr>
</table>

### address_family

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Set the address family that Sunshine will use.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            ipv4
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            address_family = both
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="2">Choices</td>
        <td>ipv4</td>
        <td>IPv4 only</td>
    </tr>
    <tr>
        <td>both</td>
        <td>IPv4+IPv6</td>
    </tr>
</table>

### bind_address

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Set the IP address to bind Sunshine to. This is useful when you have multiple network interfaces
            and want to restrict Sunshine to a specific one. If not set, Sunshine will bind to all available
            interfaces (0.0.0.0 for IPv4 or :: for IPv6).
            <br><br>
            <strong>Note:</strong> The address must exist on the host and be compatible with address_family.
            An IPv4 address works with either "ipv4" or "both"; when used with "both", Sunshine listens only
            on that IPv4 address. An IPv6 address requires address_family to be set to "both".
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">
            Empty, binds to all interfaces
            </td>
    </tr>
    <tr>
        <td>Example (IPv4)</td>
        <td colspan="2">@code{}
            bind_address = 192.168.1.100
            @endcode</td>
    </tr>
    <tr>
        <td>Example (IPv6)</td>
        <td colspan="2">@code{}
            bind_address = 2001:db8::1
            @endcode</td>
    </tr>
    <tr>
        <td>Example (Loopback)</td>
        <td colspan="2">@code{}
            bind_address = 127.0.0.1
            @endcode</td>
    </tr>
</table>

### port

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Set the family of ports used by Sunshine.
            Changing this value will offset other ports as shown in config UI.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            47989
            @endcode</td>
    </tr>
    <tr>
        <td>Range</td>
        <td colspan="2">1029-65514</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            port = 47989
            @endcode</td>
    </tr>
</table>

### origin_web_ui_allowed

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The origin of the remote endpoint address that is not denied for HTTPS Web UI.
            "LAN" covers the private ranges (10/8, 172.16/12, 192.168/16, 169.254/16, fc00::/7,
            fe80::/64) and Tailscale's 100.64.0.0/10 and fd7a:115c:a1e0::/48, so `lan` keeps the
            web UI reachable over Tailscale. Repeated failed sign-ins lock the source address out
            (5 attempts, then 30 s doubling up to 15 min).
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            lan
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            origin_web_ui_allowed = lan
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>pc</td>
        <td>Only localhost may access the web ui</td>
    </tr>
    <tr>
        <td>lan</td>
        <td>Only LAN devices may access the web ui</td>
    </tr>
    <tr>
        <td>wan</td>
        <td>Anyone may access the web ui</td>
    </tr>
</table>

### csrf_allowed_origins

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Comma-separated list of additional allowed origins for CSRF protection. These origins will be
            appended to the default allowed origins (localhost variants and the configured web UI port).
            Requests from allowed origins can access state-changing API endpoints without CSRF tokens.
            <br><br>
            @attention{Only add origins you trust. Each origin must be a complete URL prefix
            including protocol and host (e.g., https://example.com). Port numbers are optional.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">
            Empty, uses built-in defaults: https://localhost, https://127.0.0.1, https://[::1],
            with configured UI port variants
            </td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            csrf_allowed_origins = https://myapp.local,https://custom.domain.com
            @endcode</td>
    </tr>
</table>

### external_ip

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            If no external IP address is given, Sunshine will attempt to automatically detect external ip-address.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">Automatic</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            external_ip = 123.456.789.12
            @endcode</td>
    </tr>
</table>

### lan_encryption_mode

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            This determines when encryption will be used when streaming over your local network.
            @warning{Encryption can reduce streaming performance, particularly on less powerful hosts and clients.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            0
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            lan_encryption_mode = 0
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>0</td>
        <td>encryption will not be used</td>
    </tr>
    <tr>
        <td>1</td>
        <td>encryption will be used if the client supports it</td>
    </tr>
    <tr>
        <td>2</td>
        <td>encryption is mandatory and unencrypted connections are rejected</td>
    </tr>
</table>

### wan_encryption_mode

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            This determines when encryption will be used when streaming over the Internet.
            @warning{Encryption can reduce streaming performance, particularly on less powerful hosts and clients.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            1
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            wan_encryption_mode = 1
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>0</td>
        <td>encryption will not be used</td>
    </tr>
    <tr>
        <td>1</td>
        <td>encryption will be used if the client supports it</td>
    </tr>
    <tr>
        <td>2</td>
        <td>encryption is mandatory and unencrypted connections are rejected</td>
    </tr>
</table>

### ping_timeout

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            How long to wait, in milliseconds, for data from Moonlight before shutting down the stream.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            10000
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            ping_timeout = 10000
            @endcode</td>
    </tr>
</table>

### packetsize

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Limit the packetsize to avoid fragmentation on a low MTU link.
            @note{This helps avoid packet loss and micro-stutter on a layer 2 VPN with
            clients that cannot configure this value, e.g. Moonlight for Android/iOS.
            }
            @tip{To discover the optimal value:
            <ul>
                <li>Send ping to the server with don't fragment flag (DF)</li>
                <li>Find the size of the largest replay, and subtract 16</li>
                <li>Monitor the traffic to ensure no fragmentation</li>
            </ul>
            If using a VPN tunnel:
            <ul>
                <li>Set MTU on the TUN/TAP interface, and</li>
                <li>Ensure no fragmentation both inside and outside the tunnel</li>
                <li>Max UDP size = MTU size - 28</li>
                <li>`packetsize` = max UDP size - 16</li>
                <li>Monitor the traffic to ensure no fragmentation</li>
            </ul>
            Sample calculation for OpenVPN layer 2, using IPv4:
            <ul>
                <li>1428 bytes for max ICMP/UDP size outside the tunnel</li>
                <li>Subtract the OpenVPN overhead: 24 bytes (may vary)</li>
                <li>1404 bytes for Ethernet inside the tunnel</li>
                <li>Subtract the Ethernet header: 14 bytes</li>
                <li>1390 bytes for MTU inside the tunnel</li>
                <li>Subtract the IPv4 header: 20 bytes</li>
                <li>Subtract the UDP header: 8 bytes</li>
                <li>1362 bytes for UDP payload</li>
                <li>Subtract: 16 bytes</li>
                <li>1346 bytes for `packetsize`</li>
            </ul>
            }
            @warning{Reduce the bitrate when using low values.
            Values larger than 1456 require jumbo frames.
            }
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            0
            @endcode</td>
    </tr>
    <tr>
        <td>Range</td>
        <td colspan="2">0, 200-65535</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            packetsize = 1346
            @endcode</td>
    </tr>
</table>

### network_probe_enabled

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Let paired devices test the connection before streaming (Nova; `/api/network/probe`, compatible
            with Sunshine-Foundation). The device times a few small requests for round-trip time and jitter,
            then downloads up to 4 MB of random data for throughput; Nova also reports the TCP retransmissions
            it saw as packet loss. Refused while a stream is running, and limited to one test per device every
            5 seconds.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            network_probe_enabled = disabled
            @endcode</td>
    </tr>
</table>

### web_client

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Run Nova's browser client (Linux), so games can be played in a web browser without an app. It is
            [moonlight-web-stream](https://github.com/MrCreativ3001/moonlight-web-stream) (GPL-3.0), run by Nova
            as a separate program. It serves HTTPS with Nova's certificate on `port + 6` and streams over WebRTC
            on UDP `port + 1011` to `port + 1030`. People sign in with the web UI account and session. It
            accepts the addresses [origin_web_ui_allowed](#origin_web_ui_allowed) allows, but never more than
            LAN: `pc` means this computer only, and `lan` or `wan` both mean LAN, link-local and Tailscale.
            It pairs with Nova the first time it is used and then appears in Devices as "Browser client".
            The setting takes effect straight away, without a restart. It is only available when the package
            includes the browser client (`tools/nova-web-client`).
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            web_client = enabled
            @endcode</td>
    </tr>
</table>

## Config Files

### file_apps

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The application configuration file path. The file contains a JSON formatted list of applications that
            can be started by Moonlight.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            apps.json
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            file_apps = apps.json
            @endcode</td>
    </tr>
</table>

### credentials_file

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The file where user credentials for the UI are stored.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            sunshine_state.json
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            credentials_file = sunshine_state.json
            @endcode</td>
    </tr>
</table>

### log_path

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The path where the current Sunshine log is stored. Each time Sunshine starts, up to five previous
            logs are retained by appending <code>.1</code> through <code>.5</code> to this path.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            sunshine.log
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            log_path = sunshine.log
            @endcode</td>
    </tr>
</table>

### pkey

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The private key used for the web UI and Moonlight client pairing. For best compatibility,
            this should be an RSA-2048 private key.
            @warning{Not all Moonlight clients support ECDSA keys or RSA key lengths other than 2048 bits.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            credentials/cakey.pem
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            pkey = /dir/pkey.pem
            @endcode</td>
    </tr>
</table>

### cert

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The certificate used for the web UI and Moonlight client pairing. For best compatibility,
            this should have an RSA-2048 public key.
            @warning{Not all Moonlight clients support ECDSA keys or RSA key lengths other than 2048 bits.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            credentials/cacert.pem
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            cert = /dir/cert.pem
            @endcode</td>
    </tr>
</table>

### file_state

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The file where current state of Sunshine is stored.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            sunshine_state.json
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            file_state = sunshine_state.json
            @endcode</td>
    </tr>
</table>

## Advanced

### fec_percentage

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Percentage of error correcting packets per data packet in each video frame.
            @warning{Higher values can correct for more network packet loss,
            but at the cost of increasing bandwidth usage.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            20
            @endcode</td>
    </tr>
    <tr>
        <td>Range</td>
        <td colspan="2">1-255</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            fec_percentage = 20
            @endcode</td>
    </tr>
</table>

### qp

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Quantization Parameter. Some devices don't support Constant Bit Rate. For those devices, QP is used instead.
            @warning{Higher value means more compression, but less quality.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            28
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            qp = 28
            @endcode</td>
    </tr>
</table>

### min_threads

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Minimum number of CPU threads used for encoding.
            @note{Increasing the value slightly reduces encoding efficiency, but the tradeoff is usually worth it to
            gain the use of more CPU cores for encoding. The ideal value is the lowest value that can reliably encode
            at your desired streaming settings on your hardware.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            2
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            min_threads = 2
            @endcode</td>
    </tr>
</table>

### hevc_mode

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Allows the client to request HEVC Main or HEVC Main10 video streams.
            @warning{HEVC is more CPU-intensive to encode, so enabling this may reduce performance when using software
            encoding.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            0
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            hevc_mode = 2
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="4">Choices</td>
        <td>0</td>
        <td>advertise support for HEVC based on encoder capabilities (recommended)</td>
    </tr>
    <tr>
        <td>1</td>
        <td>do not advertise support for HEVC</td>
    </tr>
    <tr>
        <td>2</td>
        <td>advertise support for HEVC Main profile</td>
    </tr>
    <tr>
        <td>3</td>
        <td>advertise support for HEVC Main and Main10 (HDR) profiles</td>
    </tr>
</table>

### av1_mode

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Allows the client to request AV1 Main 8-bit or 10-bit video streams.
            @warning{AV1 is more CPU-intensive to encode, so enabling this may reduce performance when using software
            encoding.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            0
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            av1_mode = 2
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="4">Choices</td>
        <td>0</td>
        <td>advertise support for AV1 based on encoder capabilities (recommended)</td>
    </tr>
    <tr>
        <td>1</td>
        <td>do not advertise support for AV1</td>
    </tr>
    <tr>
        <td>2</td>
        <td>advertise support for AV1 Main 8-bit profile</td>
    </tr>
    <tr>
        <td>3</td>
        <td>advertise support for AV1 Main 8-bit and 10-bit (HDR) profiles</td>
    </tr>
</table>

### capture

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Force specific screen capture method.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">Automatic.
            Sunshine will use the first capture method available in the order of the table above.</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            capture = kms
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="6">Choices</td>
        <td>nvfbc</td>
        <td>Use NVIDIA Frame Buffer Capture to capture direct to GPU memory. This is usually the fastest method for
            NVIDIA cards. NvFBC does not have native Wayland support and does not work with XWayland.
            @note{Applies to Linux only.}</td>
    </tr>
    <tr>
        <td>wlr</td>
        <td>Capture for wlroots based Wayland compositors via wlr-screencopy-unstable-v1. It is possible to capture
            virtual displays in e.g. Hyprland using this method.
            @note{Applies to Linux only.}</td>
    </tr>
    <tr>
        <td>kms</td>
        <td>DRM/KMS screen capture from the kernel. This requires that Sunshine has `cap_sys_admin` capability.
            @note{Applies to Linux only.}</td>
    </tr>
    <tr>
        <td>kwin</td>
        <td>Capture with KDE/KWin Wayland compositor via KDE screencasting.
            @note{Applies to Linux only.}</td>
    </tr>
    <tr>
        <td>x11</td>
        <td>Uses XCB. This is the slowest and most CPU intensive so should be avoided if possible.
            @note{Applies to FreeBSD and Linux only.}</td>
    </tr>
    <tr>
        <td>ddx</td>
        <td>Use DirectX Desktop Duplication API to capture the display. This is well-supported on Windows machines.
            @note{Applies to Windows only.}</td>
    </tr>
    <tr>
        <td>wgc</td>
        <td>(beta feature) Use Windows.Graphics.Capture to capture the display.
            @note{Applies to Windows only.}
            @attention{This capture method is not compatible with the Sunshine service.}</td>
    </tr>
</table>

### capture_pacing

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            How the KMS capture loop schedules frame grabs (Nova).
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            capture_pacing = auto
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            capture_pacing = vblank
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>auto</td>
        <td>Pace on display vblank when the client framerate fits the display refresh;
            fall back to a timer when the client asks for more fps than the display refreshes.</td>
    </tr>
    <tr>
        <td>vblank</td>
        <td>Always wake on DRM CRTC sequence events (at scanout), minimizing sampling staleness.</td>
    </tr>
    <tr>
        <td>timer</td>
        <td>Steady-clock pacing, the pre-Nova behavior.</td>
    </tr>
</table>

### display_follow

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Switch the host display to the connecting device's resolution and refresh rate on every
            stream start (Nova) — launching or resuming an app, including when another device or a new
            resolution joins an app that is already running — and restore it after the last device
            disconnects. Runs `display_follow_cmd` for Mirror streams (Nebula's "Play on desktop",
            or the app's `nova-display-mode`) and for clients that don't choose a mode. A stream in
            Virtual display mode gets its own screen instead and leaves the desktop as it is (see
            `virtual_display`).
            While another device is streaming, the current mode is kept. Apps whose own prep command
            still runs the same script are skipped on launch to avoid switching twice.
            @note{Applies to Linux and FreeBSD.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            display_follow = virtual
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            display_follow = off
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="2">Choices</td>
        <td>virtual</td>
        <td>Follow the device's mode on every connect.</td>
    </tr>
    <tr>
        <td>off</td>
        <td>Never change the display (per-app prep commands still run).</td>
    </tr>
</table>

### display_follow_cmd

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Command used by `display_follow` (Nova). It is run as `<cmd> set` with
            `SUNSHINE_CLIENT_WIDTH`, `SUNSHINE_CLIENT_HEIGHT`, `SUNSHINE_CLIENT_FPS` and `NOVA_DISPLAY_MODE`
            set, and as `<cmd> restore` afterwards, with a 10 second timeout. Skipped when the file does not
            exist; empty disables the feature.
            @note{Applies to Linux and FreeBSD.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            display_follow_cmd = /usr/local/bin/sunshine-resolution.sh
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            display_follow_cmd = /home/me/bin/set-display.sh
            @endcode</td>
    </tr>
</table>

### virtual_display

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            What a stream in Virtual display mode (Nebula's "Virtual display", or an app's
            `nova-display-mode = virtual`) gets (Nova). With `headless_x`, Nova starts a separate
            X server for it (`Xorg :N -seat seat-nova`, the first free display from `:20`) on the
            NVIDIA GPU, with no outputs and a screen at exactly the device's resolution. The app is
            launched there (`DISPLAY=:N`, `PULSE_SINK` set to Nova's capture sink, and the frame cap
            below), NvFBC captures only that screen, and Nova's keyboard, mouse, touch and pen are
            moved to it. The desktop on `:0` keeps its resolution, windows, pointer and default
            audio output. The screen is removed when the last device disconnects, which also ends
            the app on it; a crashed run's screen is cleaned up at the next start.
            One virtual display runs at a time: a second device that connects while it runs joins
            the same stream.
            On NVIDIA it requires the proprietary driver with NvFBC (`capture = nvfbc`), Xorg
            (`/usr/lib/xorg/Xorg`) and xrandr. On Intel and AMD the screen comes from labwc, a small
            compositor without a monitor, with an Xwayland server filling it; that requires the
            `labwc`, `xwayland` and `wlr-randr` packages (AMD is untested). When the screen can't start,
            the stream shows the desktop and the web UI's Overview says why. The input seat needs the packaged udev rule
            `61-nova-host-vd-seat.rules` (without it, input is disabled for the stream so it can't
            reach the desktop). Apps started through an already running Steam client open where
            Steam runs, not on the virtual display.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            virtual_display = headless_x
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            virtual_display = off
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="2">Choices</td>
        <td>headless_x</td>
        <td>A separate headless X server per Virtual display session.</td>
    </tr>
    <tr>
        <td>off</td>
        <td>Virtual display runs `display_follow_cmd` like Mirror (resizes the desktop).</td>
    </tr>
</table>

### virtual_display_wm

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Window manager Nova starts on the virtual display (Nova), run through `/bin/sh -c`.
            It gives windows focus, fullscreen and decorations. A second desktop session for the
            same user (such as Cinnamon) is not recommended, because it shares D-Bus and settings
            with the live desktop. `none` starts no window manager.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            virtual_display_wm = openbox
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            virtual_display_wm = none
            @endcode</td>
    </tr>
</table>

### virtual_display_session

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            What Nova runs on the virtual display (Nova). `desktop` starts Nova's desktop session,
            `nova-vd-session`: the user's Cinnamon wallpaper (`org.cinnamon.desktop.background`,
            else Nova's own), desktop icons (`nemo-desktop`), a `tint2` panel with a launcher, task
            list and clock, and an Openbox menu (right-click an empty part of the panel; a
            right-click on the desktop opens nemo's own menu) with a terminal, the file manager, a
            browser, Lutris and the Nova Library games. Apps with a command still launch directly,
            with the desktop behind them. `bare` starts only `virtual_display_wm`.
            <br><br>
            The session is kept apart from the desktop on `:0`: it has its own D-Bus session bus
            (`dbus-run-session`), because nemo, nemo-desktop and gnome-terminal are single-instance
            apps that would otherwise open their windows on `:0`; it reads and writes a copy of the
            user's dconf database (`~/.config/dconf/nova_virtual_display`); and the browser uses its
            own profile (`~/.config/nova-host/virtual-display-browser`), since Chrome hands a window
            to the instance already running on `:0`. Missing tools are skipped (no panel without
            tint2, no icons without nemo-desktop, a plain background without ImageMagick).
            <br><br>
            Library apps launched on the virtual display get the same treatment, so they open there
            and not on `:0` where a copy may already run:
            <ul>
              <li>Chromium-family browsers (`google-chrome*`, `chromium*`, `brave*`,
                `microsoft-edge*`, `vivaldi*`, `opera*`) and Electron apps (`code`, `discord`,
                `slack` and others, also recognised by their `resources.pak` and `resources/app.asar`)
                get `--user-data-dir`: Google Chrome the session browser's
                `~/.config/nova-host/virtual-display-browser` (sign in once for both), the others
                `~/.config/nova-host/virtual-display-profiles/<name>`.</li>
              <li>Firefox gets `--no-remote --profile ~/.config/nova-host/virtual-display-profiles/firefox`
                (the session's browser uses the same one).</li>
              <li>Flatpak apps (`flatpak run <id>`) keep that profile inside their own data folder,
                `~/.var/app/<id>/nova-virtual-display`.</li>
              <li>Apps join the session's private D-Bus and dconf copy (published in
                `session/app-env.json` of the display's state folder), so gnome-terminal, nemo,
                Lutris and other single-instance D-Bus apps open on the virtual display. Games started
                through nova-proton-run, umu-run, Wine or Steam keep the user's bus (GameMode).</li>
            </ul>
            A command that already picks a profile (`--user-data-dir`, `-P`, `--profile`,
            `--no-remote`, `--new-instance`) is left as it is, and the log says what was changed. To
            keep the desktop's profile and bus for one app (it then opens in the copy already
            running on `:0`), set `"nova-vd-share-profile": true` on it in apps.json.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            virtual_display_session = desktop
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            virtual_display_session = bare
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="2">Choices</td>
        <td>desktop</td>
        <td>Wallpaper, icons, panel and menu.</td>
    </tr>
    <tr>
        <td>bare</td>
        <td>Only the window manager (a stream with no app shows a black screen).</td>
    </tr>
</table>

### virtual_display_steam

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            What Nova does when a Steam game is launched on a virtual display while Steam is already
            open on another display, normally the desktop on `:0` (Nova). Steam runs once per user:
            `steam steam://rungameid/N` started for `:20` only passes the request to the Steam that is
            already running, and that Steam opens the game on its own display, so the stream shows
            an empty desktop while the game appears on the host's monitor. Steam has no option to run a
            second copy or to open one game on another display, so something has to give:
            <ul>
              <li>`restart` closes Steam on the desktop with `steam -shutdown` (it saves and syncs as
                usual) and lets the launch start it again on the virtual display. Nova refuses the
                launch instead, with a message, while a Steam game is still running on the desktop,
                and when Steam takes longer than 20 seconds to close. When the app ends, Nova closes
                that Steam and starts it on the desktop again with `steam -silent` (in its own
                systemd scope, so restarting Nova doesn't close it). The cost: Steam restarts twice,
                which takes a few seconds each way, and its window is on the virtual display, not the
                desktop, during the stream.</li>
              <li>`refuse` doesn't start the game; the client shows "Steam is open on the host's
                screen... Close Steam on the host and try again." Nothing on the host changes.</li>
              <li>`desktop` starts it anyway, as before: the game opens on the host's screen, and the
                log says why.</li>
            </ul>
            Nova only acts when Steam belongs to the user Nova runs as and its `DISPLAY` is not the
            virtual display's; a Steam already running on the virtual display, or none at all, needs
            nothing. An app can override this with `"nova-vd-steam": "restart"`, `"refuse"` or
            `"desktop"` in apps.json (the app editor shows the choice for Steam commands).
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            virtual_display_steam = restart
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            virtual_display_steam = refuse
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>restart</td>
        <td>Move Steam to the virtual display for the stream, then back.</td>
    </tr>
    <tr>
        <td>refuse</td>
        <td>Don't start the game; tell the client to close Steam on the host first.</td>
    </tr>
    <tr>
        <td>desktop</td>
        <td>Start it anyway; the game opens where Steam already runs.</td>
    </tr>
</table>

### virtual_display_linger

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Seconds a virtual display with no app running and a Mirror display mode outlive the
            last disconnect (Nova). A device that reconnects within that time, for example after
            changing the resolution during a stream (the client disconnects and resumes at the new
            size), gets the same display back, resized to its new mode, and the desktop on `:0` is
            not restored in between. A virtual display with an app running on it is always kept
            until the app is quit or exits (see `app_idle_quit_hours`). `0` tears down on
            disconnect.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            virtual_display_linger = 30
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            virtual_display_linger = 0
            @endcode</td>
    </tr>
</table>

### app_idle_quit_hours

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Disconnecting never ends the running app (Nova): on Mirror it keeps running on the
            desktop (whose display mode is put back), and on a Virtual display the display, its
            desktop session and input devices stay while the app runs. A device resumes it later.
            The app ends when it is quit (the client's Quit, "Close app" in the web UI), when it
            exits by itself, or, with this set, after that many hours with no device connected.
            `0` never quits it.
            <br><br>
            "Exits by itself" follows the app's processes, not only the command Nova started: its
            process group (also processes whose parent exited) and every process started under it.
            A Proton game counts as ended once only Wine and Proton helpers are left (wineserver,
            services.exe, explorer.exe, umu-run, pressure-vessel...) for 3 seconds; they are then
            ended too. A game's own launcher (for example the Rockstar Games Launcher) is part of
            the game and keeps it running. A command that exits within 5 seconds of launch while
            nothing of it is left (auto-detach) can't be followed: it counts as running until it is
            quit, and `GET /nova/v1/running` reports `"tracked": false` for it.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            app_idle_quit_hours = 0
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            app_idle_quit_hours = 6
            @endcode</td>
    </tr>
</table>

### virtual_display_fps_cap

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Frame cap for apps launched on the virtual display (Nova). The screen has no refresh of
            its own, so an uncapped game renders as fast as the GPU allows. Nova sets
            `DXVK_FRAME_RATE`, `VKD3D_FRAME_RATE` and `__GL_SYNC_TO_VBLANK=0`, and when MangoHud is
            installed, `MANGOHUD=1` with `MANGOHUD_CONFIG=fps_limit=<fps>,no_display` and its OpenGL
            library in `LD_PRELOAD`. `0` caps at the device's frame rate, `-1` sets no cap, any other
            value caps at that rate.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            virtual_display_fps_cap = 0
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            virtual_display_fps_cap = 60
            @endcode</td>
    </tr>
</table>

### mic_enabled

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Accept microphone audio from connecting clients (Voidlink and Moonlight forks with
            mic redirection). Creates a virtual "Nova Mic" source in PipeWire that any
            application can use.
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            mic_enabled = enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            mic_enabled = disabled
            @endcode</td>
    </tr>
</table>

### encoder

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Force a specific encoder.
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">Sunshine will use the first encoder that is available.</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            encoder = nvenc
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="5">Choices</td>
        <td>nvenc</td>
        <td>For NVIDIA graphics cards</td>
    </tr>
    <tr>
        <td>quicksync</td>
        <td>For Intel graphics cards</td>
    </tr>
    <tr>
        <td>amdvce</td>
        <td>For AMD graphics cards</td>
    </tr>
    <tr>
        <td>vaapi</td>
        <td>Use VA-API (AMD, Intel)</td>
    </tr>
    <tr>
        <td>vulkan</td>
        <td>Use Vulkan encoder (AMD, Intel, NVIDIA).
            @note{Applies to Linux only.}</td>
    </tr>
    <tr>
        <td>software</td>
        <td>Encoding occurs on the CPU</td>
    </tr>
</table>

## NVIDIA NVENC Encoder

### nvenc_backend

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Choose the NVENC implementation on Linux. The native encoder takes the CUDA frames from NvFBC
            straight to NVENC and answers a client's loss report with reference frame invalidation (RFI):
            the encoder stops referencing the lost frames and keeps sending small P-frames instead of a full
            IDR frame, so there is no bitrate spike after loss. FFmpeg NVENC (`h264_nvenc`/`hevc_nvenc`)
            can't invalidate reference frames and sends an IDR frame for every loss.
            The native encoder needs NvFBC capture and NVIDIA driver 470 or newer. It encodes H.264 and HEVC
            8-bit (4:2:0 and 4:4:4); it has no 10-bit input, so HDR streams use FFmpeg NVENC.
            With `auto`, Nova tries the native encoder when it probes encoders and uses FFmpeg NVENC when that
            fails; a stream whose native session fails to start also switches to FFmpeg NVENC.

            Measured on a GTX 1080 Ti (Pascal, driver 580) at 1920x1080 and 2340x1080, 120 fps, 40-50 Mbps,
            P1 with quarter-resolution two-pass and spatial AQ, with 3 frames lost three times in 3 s:
            the loss-free quality of both implementations is identical (same NVENC settings), encode time
            is the same or up to 0.1-0.2 ms lower on the native path, and there is no size spike in either
            (the one-frame VBV caps an IDR frame at the size of a P-frame). The difference is what the
            client sees after a loss: the native RFI recovery frame is within 0.1 dB of the loss-free stream,
            while the FFmpeg IDR frame is 2.1-2.3 dB worse and the picture needs about 50-60 frames to
            catch up. Pascal reports no "multiple reference frames" capability; Nova still keeps a 5-frame
            DPB there because RFI needs it and works with it (a stream with the lost frames removed decodes
            cleanly). A loss report has to arrive within 4 frames of the lost frame (33 ms at 120 fps) for
            RFI; later reports get an IDR frame.
            The `nvenc_preset`, `nvenc_twopass`, `nvenc_spatial_aq`, `nvenc_vbv_increase` and
            `nvenc_h264_cavlc` options apply to both implementations.
            @note{This option only applies when using NVENC [encoder](#encoder).}
            @note{Applies to Linux only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            auto
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_backend = native
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>auto</td>
        <td>Native encoder, FFmpeg NVENC when native doesn't work.</td>
    </tr>
    <tr>
        <td>native</td>
        <td>Native encoder only. When it doesn't work, Nova probes the other encoders but never FFmpeg NVENC.</td>
    </tr>
    <tr>
        <td>ffmpeg</td>
        <td>FFmpeg NVENC only, without reference frame invalidation.</td>
    </tr>
</table>

### nvenc_preset

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            NVENC encoder performance preset.
            Higher numbers improve compression (quality at given bitrate) at the cost of increased encoding latency.
            Recommended to change only when limited by network or decoder, otherwise similar effect can be accomplished
            by increasing bitrate.
            @note{This option only applies when using NVENC [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            1
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_preset = 1
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="7">Choices</td>
        <td>1</td>
        <td>P1 (fastest)</td>
    </tr>
    <tr>
        <td>2</td>
        <td>P2</td>
    </tr>
    <tr>
        <td>3</td>
        <td>P3</td>
    </tr>
    <tr>
        <td>4</td>
        <td>P4</td>
    </tr>
    <tr>
        <td>5</td>
        <td>P5</td>
    </tr>
    <tr>
        <td>6</td>
        <td>P6</td>
    </tr>
    <tr>
        <td>7</td>
        <td>P7 (slowest)</td>
    </tr>
</table>

### nvenc_twopass

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Enable two-pass mode in NVENC encoder.
            This allows to detect more motion vectors, better distribute bitrate across the frame and more strictly
            adhere to bitrate limits. Disabling it is not recommended since this can lead to occasional bitrate
            overshoot and subsequent packet loss.
            @note{This option only applies when using NVENC [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            quarter_res
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_twopass = quarter_res
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>disabled</td>
        <td>One pass (fastest)</td>
    </tr>
    <tr>
        <td>quarter_res</td>
        <td>Two passes, first pass at quarter resolution (faster)</td>
    </tr>
    <tr>
        <td>full_res</td>
        <td>Two passes, first pass at full resolution (slower)</td>
    </tr>
</table>

### nvenc_spatial_aq

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Assign higher QP values to flat regions of the video.
            Recommended to enable when streaming at lower bitrates.
            @note{This option only applies when using NVENC [encoder](#encoder).}
            @warning{Enabling this option may reduce performance.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_spatial_aq = disabled
            @endcode</td>
    </tr>
</table>

### nvenc_vbv_increase

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Single-frame VBV/HRD percentage increase.
            By default Sunshine uses single-frame VBV/HRD, which means any encoded video frame size is not expected to
            exceed requested bitrate divided by requested frame rate. Relaxing this restriction can be beneficial and
            act as low-latency variable bitrate, but may also lead to packet loss if the network doesn't have buffer
            headroom to handle bitrate spikes. Maximum accepted value is 400, which corresponds to 5x increased
            encoded video frame upper size limit.
            @note{This option only applies when using NVENC [encoder](#encoder).}
            @warning{Can lead to network packet loss.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            0
            @endcode</td>
    </tr>
    <tr>
        <td>Range</td>
        <td colspan="2">0-400</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_vbv_increase = 0
            @endcode</td>
    </tr>
</table>

### nvenc_realtime_hags

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Use realtime gpu scheduling priority in NVENC when hardware accelerated gpu scheduling (HAGS) is enabled
            in Windows. Currently, NVIDIA drivers may freeze in encoder when HAGS is enabled, realtime priority is used
            and VRAM utilization is close to maximum. Disabling this option lowers the priority to high, sidestepping
            the freeze at the cost of reduced capture performance when the GPU is heavily loaded.
            @note{This option only applies when using NVENC [encoder](#encoder).}
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_realtime_hags = enabled
            @endcode</td>
    </tr>
</table>

### nvenc_split_encode

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Split the encoding of each video frame over multiple NVENC hardware units.
            Significantly reduces encoding latency with a marginal compression efficiency penalty.
            This option is ignored if your GPU has a singular NVENC unit.
            @note{This option only applies when using NVENC [encoder](#encoder) with HEVC or AV1.}
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            driver_decides
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_split_encode = driver_decides
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>disabled</td>
        <td>Disabled</td>
    </tr>
    <tr>
        <td>driver_decides</td>
        <td>The NVIDIA driver will automatically enable split frame encoding when the following conditions are met: 2+ NVENC units, resolution is at least 4K, and the preset is P1-P4.</td>
    </tr>
    <tr>
        <td>enabled</td>
        <td>Enabled</td>
    </tr>
</table>

### nvenc_latency_over_power

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Adaptive P-State algorithm which NVIDIA drivers employ doesn't work well with low latency streaming,
            so Sunshine requests high power mode explicitly.
            @note{This option only applies when using NVENC [encoder](#encoder).}
            @warning{Disabling this is not recommended since this can lead to significantly increased encoding latency.}
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_latency_over_power = enabled
            @endcode</td>
    </tr>
</table>

### nvenc_opengl_vulkan_on_dxgi

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Sunshine can't capture fullscreen OpenGL and Vulkan programs at full frame rate unless they present on
            top of DXGI. With this option enabled Sunshine changes global Vulkan/OpenGL present method to
            "Prefer layered on DXGI Swapchain". This is system-wide setting that is reverted on Sunshine program exit.
            @note{This option only applies when using NVENC [encoder](#encoder).}
            @note{Applies to Windows only.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_opengl_vulkan_on_dxgi = enabled
            @endcode</td>
    </tr>
</table>

### nvenc_h264_cavlc

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Prefer CAVLC entropy coding over CABAC in H.264 when using NVENC.
            CAVLC is outdated and needs around 10% more bitrate for same quality, but provides slightly faster
            decoding when using software decoder.
            @note{This option only applies when using H.264 format with the
            NVENC [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_h264_cavlc = disabled
            @endcode</td>
    </tr>
</table>

### nvenc_intra_refresh

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Enable intra-refresh for every H.264 and HEVC stream. The encoder codes a band of blocks as intra
            in each frame, one wave every 300 frames, so leftover corruption heals by itself. It is not a loss
            recovery method on its own: Moonlight clients still report lost frames and get reference frame
            invalidation or an IDR frame. Clients can request intra-refresh themselves; this option turns it
            on for all clients. It needs GPU support (the encoder logs it when it's unavailable).
            On Pascal (measured on a GTX 1080 Ti, driver 580) the encoder rejects reference frame invalidation
            for H.264 while intra-refresh is on, so H.264 losses then get IDR frames; HEVC keeps RFI. Without
            loss it costs about 0.03 dB (H.264) to 0.09 dB (HEVC) of PSNR. Leave it off unless a client shows
            artifacts that last.
            @note{This option only applies when using the native NVENC encoder (Windows, or Linux with
            [nvenc_backend](#nvenc_backend) `auto` or `native`).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            nvenc_intra_refresh = enabled
            @endcode</td>
    </tr>
</table>

## Intel QuickSync Encoder

### qsv_preset

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The encoder preset to use.
            @note{This option only applies when using quicksync [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            medium
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            qsv_preset = medium
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="7">Choices</td>
        <td>veryfast</td>
        <td>fastest (lowest quality)</td>
    </tr>
    <tr>
        <td>faster</td>
        <td>faster (lower quality)</td>
    </tr>
    <tr>
        <td>fast</td>
        <td>fast (low quality)</td>
    </tr>
    <tr>
        <td>medium</td>
        <td>medium (default)</td>
    </tr>
    <tr>
        <td>slow</td>
        <td>slow (good quality)</td>
    </tr>
    <tr>
        <td>slower</td>
        <td>slower (better quality)</td>
    </tr>
    <tr>
        <td>veryslow</td>
        <td>slowest (best quality)</td>
    </tr>
</table>

### qsv_coder

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The entropy encoding to use.
            @note{This option only applies when using H.264 with the quicksync
            [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            auto
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            qsv_coder = auto
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>auto</td>
        <td>let ffmpeg decide</td>
    </tr>
    <tr>
        <td>cabac</td>
        <td>context adaptive binary arithmetic coding - higher quality</td>
    </tr>
    <tr>
        <td>cavlc</td>
        <td>context adaptive variable-length coding - faster decode</td>
    </tr>
</table>

### qsv_slow_hevc

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            This options enables use of HEVC on older Intel GPUs that only support low power encoding for H.264.
            @note{This option only applies when using quicksync [encoder](#encoder).}
            @caution{Streaming performance may be significantly reduced when this option is enabled.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            qsv_slow_hevc = disabled
            @endcode</td>
    </tr>
</table>

## AMD AMF Encoder

### amd_usage

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The encoder usage profile is used to set the base set of encoding parameters.
            @note{This option only applies when using amdvce [encoder](#encoder).}
            @note{The other AMF options that follow will override a subset of the settings applied by your usage
            profile, but there are hidden parameters set in usage profiles that cannot be overridden elsewhere.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            ultralowlatency
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            amd_usage = ultralowlatency
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="5">Choices</td>
        <td>transcoding</td>
        <td>transcoding (slowest)</td>
    </tr>
    <tr>
        <td>webcam</td>
        <td>webcam (slow)</td>
    </tr>
    <tr>
        <td>lowlatency_high_quality</td>
        <td>low latency, high quality (fast)</td>
    </tr>
    <tr>
        <td>lowlatency</td>
        <td>low latency (faster)</td>
    </tr>
    <tr>
        <td>ultralowlatency</td>
        <td>ultra low latency (fastest)</td>
    </tr>
</table>

### amd_rc

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The encoder rate control.
            @note{This option only applies when using amdvce [encoder](#encoder).}
            @warning{The `vbr_latency` option generally works best, but some bitrate overshoots may still occur.
            Enabling HRD allows all bitrate based rate controls to better constrain peak bitrate, but may result in
            encoding artifacts depending on your card.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            vbr_latency
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            amd_rc = vbr_latency
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="4">Choices</td>
        <td>cqp</td>
        <td>constant qp mode</td>
    </tr>
    <tr>
        <td>cbr</td>
        <td>constant bitrate</td>
    </tr>
    <tr>
        <td>vbr_latency</td>
        <td>variable bitrate, latency constrained</td>
    </tr>
    <tr>
        <td>vbr_peak</td>
        <td>variable bitrate, peak constrained</td>
    </tr>
</table>

### amd_enforce_hrd

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Enable Hypothetical Reference Decoder (HRD) enforcement to help constrain the target bitrate.
            @note{This option only applies when using amdvce [encoder](#encoder).}
            @warning{HRD is known to cause encoding artifacts or negatively affect encoding quality on certain cards.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            amd_enforce_hrd = disabled
            @endcode</td>
    </tr>
</table>

### amd_max_au_size

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Maximum Access Unit (frame) size for rate control, in bits. This is a last-resort
            control for capping oversized encoded frames that would otherwise exceed Sunshine's
            four-block FEC capacity and be sent without FEC protection.
            @note{This option only applies to H.264 and HEVC when using amdvce [encoder](#encoder).
            AV1 does not support this option.}
            @note{The FEC ceiling depends on the negotiated packet size and [fec_percentage](#fec_percentage),
            not the average bitrate or frame rate. The approximate encoded-payload ceiling is
            `4 * floor(25500 / (100 + fec_percentage)) * (packet_size - 16) * 8` bits, before
            allowing for the short frame header or codec-header replacements. With 20% FEC and
            1024-byte packets, 6400000 bits provides conservative headroom.}
            @warning{Setting this unnecessarily low can reduce image quality, especially for
            keyframes. Leave it empty unless oversized frames are actually causing FEC to be skipped.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">
            Empty, uses encoder default.
            </td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            amd_max_au_size = 6400000
            @endcode</td>
    </tr>
</table>

### amd_quality

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The quality profile controls the tradeoff between speed and quality of encoding.
            @note{This option only applies when using amdvce [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            balanced
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            amd_quality = balanced
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>speed</td>
        <td>prefer speed</td>
    </tr>
    <tr>
        <td>balanced</td>
        <td>balanced</td>
    </tr>
    <tr>
        <td>quality</td>
        <td>prefer quality</td>
    </tr>
</table>

### amd_preanalysis

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Preanalysis can increase encoding quality at the cost of latency.
            @note{This option only applies when using amdvce [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            amd_preanalysis = disabled
            @endcode</td>
    </tr>
</table>

### amd_vbaq

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Variance Based Adaptive Quantization (VBAQ) can increase subjective visual quality by prioritizing
            allocation of more bits to smooth areas compared to more textured areas.
            @note{This option only applies when using amdvce [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            amd_vbaq = enabled
            @endcode</td>
    </tr>
</table>

### amd_coder

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The entropy encoding to use.
            @note{This option only applies when using H.264 with the amdvce
            [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            auto
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            amd_coder = auto
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>auto</td>
        <td>let ffmpeg decide</td>
    </tr>
    <tr>
        <td>cabac</td>
        <td>context adaptive binary arithmetic coding - faster decode</td>
    </tr>
    <tr>
        <td>cavlc</td>
        <td>context adaptive variable-length coding - higher quality</td>
    </tr>
</table>

## VideoToolbox Encoder

### vt_coder

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The entropy encoding to use.
            @note{This option only applies when using macOS.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            auto
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            vt_coder = auto
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="3">Choices</td>
        <td>auto</td>
        <td>let ffmpeg decide</td>
    </tr>
    <tr>
        <td>cabac</td>
        <td>context adaptive binary arithmetic coding - faster decode</td>
    </tr>
    <tr>
        <td>cavlc</td>
        <td>context adaptive variable-length coding - higher quality</td>
    </tr>
</table>

### vt_software

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Force Video Toolbox to use software encoding.
            @note{This option only applies when using macOS.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            auto
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            vt_software = auto
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="4">Choices</td>
        <td>auto</td>
        <td>let ffmpeg decide</td>
    </tr>
    <tr>
        <td>disabled</td>
        <td>disable software encoding</td>
    </tr>
    <tr>
        <td>allowed</td>
        <td>allow software encoding</td>
    </tr>
    <tr>
        <td>forced</td>
        <td>force software encoding</td>
    </tr>
</table>

### vt_realtime

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Realtime encoding.
            @note{This option only applies when using macOS.}
            @warning{Disabling realtime encoding might result in a delayed frame encoding or frame drop.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            enabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            vt_realtime = enabled
            @endcode</td>
    </tr>
</table>

## VA-API Encoder

### vaapi_blbrc

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Block level based bitrate control (BLBRC) can assign different bitrate on a per-block basis. May improve quality on supported devices.
            @note{This option only applies when using the VA-API [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            vaapi_blbrc = enabled
            @endcode</td>
    </tr>
</table>

### vaapi_quality

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The quality profile controls the tradeoff between speed and quality of encoding.
            @note{This option only applies when using the VA-API [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            auto
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            vaapi_quality = auto
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="4">Choices</td>
        <td>auto</td>
        <td>driver default quality</td>
    </tr>
    <tr>
        <td>speed</td>
        <td>prefer speed</td>
    </tr>
    <tr>
        <td>balanced</td>
        <td>balanced</td>
    </tr>
    <tr>
        <td>quality</td>
        <td>prefer quality</td>
    </tr>
</table>

### vaapi_rc

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The encoder rate control.
            @note{This option only applies when using the VA-API [encoder](#encoder).}
            @warning{The automatic setting may override the driver-default rate control method to VBR and force [vaapi_strict_rc_buffer](#vaapi_strict_rc_buffer) enabled on certain configurations. Selecting another rate control manually will override this behaviour.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            auto
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            vaapi_rc = vbr
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="7">Choices</td>
        <td>auto</td>
        <td>driver default (or whitelisted override)</td>
    </tr>
        <tr>
        <td>avbr</td>
        <td>average variable bitrate</td>
    </tr>
    <tr>
        <td>cbr</td>
        <td>constant bitrate</td>
    </tr>
        <tr>
        <td>cqp</td>
        <td>constant qp mode</td>
    </tr>
    <tr>
        <td>icq</td>
        <td>intelligent qp mode</td>
    </tr>
    <tr>
        <td>qvbr</td>
        <td>quality-defined variable bitrate</td>
    </tr>
        <tr>
        <td>vbr</td>
        <td>variable bitrate</td>
    </tr>
</table>

### vaapi_strict_rc_buffer

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Enabling this option can avoid dropped frames over the network during scene changes, but video quality may
            be reduced during motion.
            @note{This option only applies for H.264 and HEVC when using VA-API [encoder](#encoder) on AMD GPUs (or when overriding the default rate control on other devices).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            disabled
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            vaapi_strict_rc_buffer = enabled
            @endcode</td>
    </tr>
</table>

## Vulkan Encoder

### vk_tune

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Encoder tuning preset. Low latency modes reduce encoding delay at the cost of quality.
            @note{This option only applies when using Vulkan [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            2
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            vk_tune = 1
            @endcode</td>
    </tr>
    <tr>
        <td>Options</td>
        <td>0 (default)</td>
        <td>Let the driver decide</td>
    </tr>
    <tr>
        <td></td>
        <td>1 (hq)</td>
        <td>High Quality</td>
    </tr>
    <tr>
        <td></td>
        <td>2 (ll)</td>
        <td>Low Latency</td>
    </tr>
    <tr>
        <td></td>
        <td>3 (ull)</td>
        <td>Ultra Low Latency</td>
    </tr>
    <tr>
        <td></td>
        <td>4 (lossless)</td>
        <td>Lossless</td>
    </tr>
</table>

### vk_rc_mode

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            Rate control mode for encoding. Auto lets the driver decide.
            @note{This option only applies when using Vulkan [encoder](#encoder).}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            2
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            vk_rc_mode = 4
            @endcode</td>
    </tr>
    <tr>
        <td>Options</td>
        <td>0</td>
        <td>Auto (driver decides)</td>
    </tr>
    <tr>
        <td></td>
        <td>1</td>
        <td>CQP (Constant QP)</td>
    </tr>
    <tr>
        <td></td>
        <td>2</td>
        <td>CBR (Constant Bitrate)</td>
    </tr>
    <tr>
        <td></td>
        <td>4</td>
        <td>VBR (Variable Bitrate)</td>
    </tr>
</table>

## Software Encoder

### sw_preset

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The encoder preset to use.
            @note{This option only applies when using software [encoder](#encoder).}
            @note{From [FFmpeg](https://trac.ffmpeg.org/wiki/Encode/H.264#preset).
            <br>
            <br>
            A preset is a collection of options that will provide a certain encoding speed to compression ratio. A slower
            preset will provide better compression (compression is quality per filesize). This means that, for example, if
            you target a certain file size or constant bit rate, you will achieve better quality with a slower preset.
            Similarly, for constant quality encoding, you will simply save bitrate by choosing a slower preset.
            <br>
            <br>
            Use the slowest preset that you have patience for.}
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            superfast
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            sw_preset = superfast
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="9">Choices</td>
        <td>ultrafast</td>
        <td>fastest</td>
    </tr>
    <tr>
        <td>superfast</td>
        <td></td>
    </tr>
    <tr>
        <td>veryfast</td>
        <td></td>
    </tr>
    <tr>
        <td>faster</td>
        <td></td>
    </tr>
    <tr>
        <td>fast</td>
        <td></td>
    </tr>
    <tr>
        <td>medium</td>
        <td></td>
    </tr>
    <tr>
        <td>slow</td>
        <td></td>
    </tr>
    <tr>
        <td>slower</td>
        <td></td>
    </tr>
    <tr>
        <td>veryslow</td>
        <td>slowest</td>
    </tr>
</table>

### sw_tune

<table>
    <tr>
        <td>Description</td>
        <td colspan="2">
            The tuning preset to use.
            @note{This option only applies when using software [encoder](#encoder).}
            @note{From [FFmpeg](https://trac.ffmpeg.org/wiki/Encode/H.264#preset).
            <br>
            <br>
            You can optionally use -tune to change settings based upon the specifics of your input.
            }
        </td>
    </tr>
    <tr>
        <td>Default</td>
        <td colspan="2">@code{}
            zerolatency
            @endcode</td>
    </tr>
    <tr>
        <td>Example</td>
        <td colspan="2">@code{}
            sw_tune = zerolatency
            @endcode</td>
    </tr>
    <tr>
        <td rowspan="6">Choices</td>
        <td>film</td>
        <td>use for high quality movie content; lowers deblocking</td>
    </tr>
    <tr>
        <td>animation</td>
        <td>good for cartoons; uses higher deblocking and more reference frames</td>
    </tr>
    <tr>
        <td>grain</td>
        <td>preserves the grain structure in old, grainy film material</td>
    </tr>
    <tr>
        <td>stillimage</td>
        <td>good for slideshow-like content</td>
    </tr>
    <tr>
        <td>fastdecode</td>
        <td>allows faster decoding by disabling certain filters</td>
    </tr>
    <tr>
        <td>zerolatency</td>
        <td>good for fast encoding and low-latency streaming</td>
    </tr>
</table>
