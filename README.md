<div align="center">
  <img src="docs/images/nova-hero.webp" alt="Nova's web page on the PC and its library in Nebula on a phone, both showing the same running game" width="100%"/>
  <h1 align="center">Nova</h1>
  <h4 align="center">Linux-first, self-hosted game stream host for Moonlight and Nebula.</h4>
  <a href="https://github.com/sponsors/F-e-n-y-x"><img src="https://img.shields.io/badge/Sponsor-GitHub-A855F7?style=flat-square&logo=githubsponsors&logoColor=white&labelColor=0A0A0B" alt="Sponsor on GitHub"></a>
  <a href="#-support-nova"><img src="https://img.shields.io/badge/Support-UPI-B7A2FF?style=flat-square&labelColor=0A0A0B" alt="Support Nova by UPI"></a>
</div>

<div align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-8b30d9?style=flat-square" alt="License"></a>
  <img src="https://img.shields.io/badge/platform-linux%20first-a855f7?style=flat-square" alt="Linux first">
  <a href="https://github.com/jacksonpate/zenith"><img src="https://img.shields.io/badge/forked%20from-jacksonpate%2Fzenith-6d1fb8?style=flat-square" alt="Forked from Zenith"></a>
  <a href="https://github.com/LizardByte/Sunshine"><img src="https://img.shields.io/badge/based%20on-LizardByte%2FSunshine-6d1fb8?style=flat-square" alt="Based on Sunshine"></a>
</div>

<br/>

Nova streams your Linux PC's desktop and games to phones, tablets and TVs. It works with any
Moonlight client, and pairs best with [Nebula](https://github.com/F-e-n-y-x/nebula), its companion
Android app.

<a href="https://github.com/F-e-n-y-x/nebula"><img src="docs/images/banner-nebula.webp" width="100%" alt="Nova plays best with Nebula, the Android app for your phone, tablet and TV. Get Nebula."></a>

## Features

<table>
  <tr>
    <td width="50%"><img src="docs/images/screens/library.webp" alt="Library: games with their covers, one running"/></td>
    <td width="50%"><img src="docs/images/screens/overview-light.webp" alt="Overview in the light theme: live preview, network and latency of the stream"/></td>
  </tr>
  <tr>
    <td><img src="docs/images/screens/devices.webp" alt="What a paired device may do: keyboard, mouse, controllers, touch and more"/></td>
    <td><img src="docs/images/screens/settings.webp" alt="Settings: the options most people change, with search"/></td>
  </tr>
</table>
<sub>The real web page with sample data. Game artwork belongs to its owners.</sub>

**Displays**
- 🪞 **Mirror** — your desktop resizes to the device's exact screen size and refresh, then
  restores when you disconnect.
- 🖥️ **Virtual display** — a separate desktop created just for the stream, at the device's size,
  with your wallpaper, icons and a taskbar. Your own desktop, windows and cursor stay untouched; the
  stream gets its own mouse, keyboard and audio. It survives quick reconnects and resolution changes.
- 📱 **Portrait streaming** and **desktop scaling** (100–200 %) on the virtual display.
- 🟢 The virtual display works on **NVIDIA** and **Intel** graphics. **AMD** uses the same way as Intel but
  hasn't been tried yet; [tell us](https://github.com/F-e-n-y-x/nova-host/issues) how it goes.

**Streaming**
- 🎮 **Native NVENC with loss recovery** — on a lost packet only the damaged frames are repaired
  (reference-frame invalidation), so the picture stays sharp instead of going soft for half a
  second. Works on older GeForce cards too (GTX 900/1000, CUDA 12.9), with zero-copy NvFBC capture.
  Falls back to FFmpeg NVENC automatically (`nvenc_backend`).
- 📶 **Adaptive bitrate** — lowers and raises the bitrate live with the network, never above your
  setting or the game's limit; plus a **connection test** that suggests a bitrate.
- 🖱️ **Local cursor** — the device draws the PC's pointer itself, so it moves instantly; the video
  carries no second pointer.
- ⌨️ **Auto keyboard** — tapping a text field on the PC opens the device's keyboard (or Nebula's PC
  keyboard), and closes it when you leave. Field contents are never read.
- 🕹️ **Controllers that just work** — correct layout in browsers, Steam, SDL and Proton games; one pad
  per device, player 1 always the one you use, the game keeps its pad across reconnects, and
  DualSense motion for gyro-capable phones.
- 🎤 **Remote microphone** ("Nova Mic") and 📋 **clipboard sync**, both ways.

**Play in a browser**
- 🌐 Stream any game to a web browser on your home network or Tailscale — no app needed. Sign in
  with your Nova login, pick a game, play with keyboard, mouse or a gamepad. Off by default.
  Built on [moonlight-web-stream](https://github.com/MrCreativ3001/moonlight-web-stream).

**Library**
- 📚 **Game library** — add games from a folder, Lutris or Steam, including non-Steam games you added to Steam. Artwork, logos and details are
  fetched automatically (Steam, SteamGridDB, IGDB), with custom artwork by upload, URL or search.
- 🎚️ **Per-game settings** — frame-rate limit, FSR, sharpening, MangoHud, a bitrate limit and power
  mode per game, set in the web UI or from Nebula.
- 🍷 **Windows games** — run through GE-Proton (umu) with a separate prefix per game; Lutris optional.

**Web UI & devices**
- 🎨 **Redesigned web UI** — live preview of your desktops and the virtual display, stream bar with a
  network graph, cards you can collapse, dark and light.
- ⚙️ **Simple settings** — the options most people change come first; search finds all the others.
- 🔐 **Per-device permissions** — decide what each paired device may do; rename or unpair anytime.
- 🏷️ **Auto device names** — pairing fills in the name for you, e.g. *Nebula from Ayush's S25 Ultra*.
- 📈 **Session history & health checks** — what streamed, how well, and what needs attention.
- 🔑 **Sign-in page** with secure sessions, "keep me signed in" and a lockout after wrong passwords.
- 😴 **Sleep and Wake-on-LAN** from the device, and **host commands** you define (per-device permission).
- ⚡ **Streaming power mode** (max GPU clocks while streaming) and **one-click updates** from releases.

See [ROADMAP.md](ROADMAP.md) for what's next.

## Install

Download the [latest release](https://github.com/F-e-n-y-x/nova-host/releases/latest):

| Platform | Package | Install |
|----------|---------|---------|
| **Ubuntu / Debian / Mint** | `nova-host-*-amd64.deb` | `sudo apt install ./nova-host-*.deb` |
| **Fedora / Nobara / Bazzite** | `nova-host-fedora-*-x86_64.rpm` | `sudo dnf install ./nova-host-*.rpm` |

Nova starts by itself, and the installer sets up the clipboard and Wake-on-LAN. Open
`https://<PC address>:47990` on the PC or any device on your home network, create a login right away
(until you do, anyone on that network can), and pair Nebula or Moonlight.
Settings live in `~/.config/nova-host/`. Nova replaces the `sunshine` and `zenith` packages and
copies their settings over on first start.

Building from source: see the [local build notes](docs/building_nova_local.md).

## Versioning

Numeric [semantic versioning](https://semver.org), tagged `nova-vX.Y.Z`. Everything before
**1.0.0** is a pre-release.

## 💜 Support Nova

Nova is free, open source and built in spare time. If it streams your games, saves you a subscription, or you just like where it's going, you can chip in — every contribution goes into development time and test hardware.

### 🌍 Anywhere in the world — GitHub Sponsors

Monthly or one-time, by card, straight through GitHub (no fee taken by GitHub).

<p align="center">
  <a href="https://github.com/sponsors/F-e-n-y-x"><img src="https://img.shields.io/badge/Sponsor_on_GitHub-%E2%9D%A4-A855F7?style=for-the-badge&logo=githubsponsors&logoColor=white&labelColor=0A0A0B" alt="Sponsor Nova on GitHub"></a>
</p>

### 🇮🇳 In India — UPI

<p align="center">
  <img src="docs/images/nova-support-upi.svg" width="640" alt="Support Nova by UPI. Scan the QR code with any UPI app, or pay to the UPI ID ayushsoni2911@okaxis (Ayush Soni).">
</p>

| | |
| :--- | :--- |
| **UPI ID** | `ayushsoni2911@okaxis` |
| **Name** | Ayush Soni |
| **Apps** | Google Pay, PhonePe, Paytm, BHIM or any UPI app (India) |

Can't send money? Starring the repo, [reporting a bug](https://github.com/F-e-n-y-x/nova-host/issues) or sharing Nova with a friend helps just as much.

## Credits & license

Developed by [Fenyx](https://github.com/F-e-n-y-x).
Nova is a fork of [Zenith](https://github.com/jacksonpate/zenith) by Jackson Pate, itself a fork of
[LizardByte/Sunshine](https://github.com/LizardByte/Sunshine) — go star them. Feature ideas from
[Apollo](https://github.com/ClassicOldSong/Apollo) and
[Sunshine-Foundation](https://github.com/AlkaidLab/foundation-sunshine), reimplemented for Linux.

Licensed [GPL-3.0](LICENSE). Third-party notices: [NOTICE](NOTICE).
