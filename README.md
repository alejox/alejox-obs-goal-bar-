<div align="center">

# 🎯 AC Goal Bar

**A progress bar for OBS Studio that moves live toward your goal on YouTube, Twitch, Kick or TikTok (likes, subscribers, followers, viewers, comments, bits or diamonds) and celebrates when you reach it.**

[![Latest release](https://img.shields.io/github/v/release/alejox/alejox-obs-goal-bar-?label=release&color=ff3d6e)](../../releases/latest)
![macOS](https://img.shields.io/badge/macOS-13%2B%20Apple%20Silicon-000000?logo=apple&logoColor=white)
![Windows](https://img.shields.io/badge/Windows-x64-0078D4?logo=windows&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-Ubuntu%2024.04%2B-E95420?logo=ubuntu&logoColor=white)
![OBS](https://img.shields.io/badge/OBS-33%2B-302E31?logo=obsstudio&logoColor=white)
[![License](https://img.shields.io/badge/license-GPL--2.0-blue)](LICENSE)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-buy%20me%20a%20coffee-FF5E5B?logo=kofi&logoColor=white)](https://ko-fi.com/alejoxcode)

**English** · [Español](README.es.md)

![AC Goal Bar: its styles, from Minimal to Glitch](docs/goal-bar.png)

[**⬇️ Download**](../../releases/latest) &nbsp;·&nbsp; [Install](#-install) &nbsp;·&nbsp; [Features](#-features) &nbsp;·&nbsp; [FAQ](#-faq)

</div>

---

A native OBS source (no browser source, no web page, no external app). YouTube, Kick and TikTok need no account or keys; Twitch connects with a one-time code.

## ✨ Features

| | Feature | What it does |
|:-:|---------|--------------|
| 📊 | **"Goal Bar" source** | An OBS source with a title, current value / goal and a bar that fills with a smooth animation. Styles: Minimal, Bold and Neon (just the bar) plus the same card styles as multi-chat and Music Now Playing — Glass, Pill, macOS window, Line, Synthwave, Neon city, Cyberpunk, Retro and Glitch (VHS, with its jumps) — and the two GTA 6 (Vice City) styles from Music Now Playing, one with a vinyl record — with background opacity, accent and text color, and size |
| ▶️ | **YouTube, public mode** | Reads the live stream's likes and subscribers from the channel's public page (`@handle`), no sign-in |
| 🟣 | **Twitch** | Followers and subscribers through the official API. Connect your account with a code on twitch.tv/activate |
| 🟢 | **Kick** | Followers and viewers of any channel, no Kick account or app needed (undocumented public endpoint, see below) |
| 🎵 | **TikTok** | Followers and viewers of any creator, plus the live stream's likes, comments and diamonds (gifts) from its live chat. No TikTok account (undocumented, see below) |
| 💬 | **Chat goals** | **Comments** (YouTube, Twitch, Kick, TikTok) with a minimum length you choose, **Bits** (Twitch) and **Paid subscriptions** (YouTube memberships, Kick subscriptions) and **Diamonds** (TikTok gifts), counted from the live chat while OBS is open |
| ✍️ | **Manual mode** | Type the current value yourself; always available |
| 🎉 | **Celebration** | When the goal is reached: a glow and confetti over the bar |
| 🎬 | **Show a source** | Shows a scene source (image, text, audio or video). Audio and video play from the start and hide when they end |
| 🔔 | **Sound** | Pick an audio file (MP3, WAV, OGG…) with its volume: the Goal Bar plays it itself, on stream and in recordings, with nothing to add to the scene, and optionally on your monitoring device |
| 🔀 | **More actions (optional)** | Switch scene (and back after N s), save a Replay Buffer clip, take a screenshot. All off by default; tests never save clips |
| ⏭️ | **Auto next goal** | After the celebration, the goal moves up by the step you choose |
| ⌨️ | **Hotkeys** | "Goal Bar: Test celebration" and "Goal Bar: Reset goal", per source |
| 🔄 | **Updates** | Checks GitHub once a day and installs a new version on the next OBS restart, after you accept |
| 🌍 | **Translations** | English and Spanish UI |

> [!NOTE]
> **YouTube rounds subscriber counts** (for example, 12.3K), even for the channel owner. A subscribers goal is therefore aligned to the next value YouTube can show. Likes are exact and are the default metric.

## 📦 Install

### Requirements

| System | Needs |
|---|---|
| **macOS** | macOS 13 or later on Apple Silicon (M1 or newer), OBS Studio 33 or later. Intel Macs are not supported |
| **Windows** | Windows 10 or 11, 64-bit, OBS Studio 33 or later |
| **Linux** | x86_64, Ubuntu 24.04 or later, with OBS Studio from the [official OBS PPA](https://launchpad.net/~obsproject/+archive/ubuntu/obs-studio) (the package is built against it). Twitch login also needs `libsecret` and a running Secret Service (GNOME Keyring or KWallet) |

Download the package for your system from **[Releases](../../releases/latest)** and **quit OBS first** (OBS cannot replace a plugin it already loaded).

### macOS

1. Download `obs-goal-bar-<version>-macos-arm64.zip` and unzip it: you get `obs-goal-bar.plugin`.
2. In Finder, press <kbd>⌘</kbd> <kbd>⇧</kbd> <kbd>G</kbd>, paste `~/Library/Application Support/obs-studio/plugins/` and press Enter. Create the `plugins` folder if it doesn't exist.
3. Copy `obs-goal-bar.plugin` into that folder (replace the old one when updating by hand).
4. The bundle isn't signed with a paid Apple developer account, so clear the quarantine flag once in Terminal:

   ```bash
   xattr -dr com.apple.quarantine ~/Library/Application\ Support/obs-studio/plugins/obs-goal-bar.plugin
   ```

5. Open OBS.

### Windows

1. Download `obs-goal-bar-<version>-windows-x64.zip` and extract it: you get the `obs-goal-bar` folder.
2. Copy that folder into `C:\ProgramData\obs-studio\plugins\`. `ProgramData` is hidden: type the path in the Explorer address bar, and create the `plugins` folder if it doesn't exist.
3. Check that this file exists: `C:\ProgramData\obs-studio\plugins\obs-goal-bar\bin\64bit\obs-goal-bar.dll`.
4. Open OBS.

### Linux

1. Download `obs-goal-bar-<version>-linux-x86_64.tar.gz`.
2. Extract it into your OBS plugins folder:

   ```bash
   mkdir -p ~/.config/obs-studio/plugins
   tar -xzf obs-goal-bar-<version>-linux-x86_64.tar.gz -C ~/.config/obs-studio/plugins
   ```

3. Open OBS.

### Check that it loaded

In OBS, **Help → Log Files → View Current Log** should show `[obs-goal-bar] loaded (version …)`, and **Goal Bar** appears when you click **+** under Sources. The Windows and Linux packages also contain these steps as `INSTALL.txt`.

**Uninstall:** quit OBS and delete `obs-goal-bar.plugin` (macOS) or the `obs-goal-bar` folder (Windows, Linux) from the plugins folder above.

## 🚀 Use it in 5 steps

1. **Add the source.** In a scene, click **+** and pick **Goal Bar**.
2. **Pick the platform.** **Manual**, **YouTube** (type your `@handle`), **Twitch** (click **Connect Twitch** and enter the code on twitch.tv/activate) **Kick** (type the channel name, see below) or **TikTok** (type the `@user`, see below).
3. **Set the goal.** Choose the metric and type the **Goal**.
4. **Decide what happens when it is reached.** Under **When the goal is reached**: the animation, a source to show and the auto next goal. Click **Test celebration** to preview it.
5. **Assign hotkeys (optional).** In **Settings → Hotkeys**, find the source and bind "Test celebration" and "Reset goal".

> [!TIP]
> The bar always shows current / goal, like its label. **Reset goal** re-arms the celebration for the current goal (and, with "Auto next goal", moves an already reached goal up by the step). It never fires the celebration itself, even when the value is already at the goal.

### 🟣 Twitch

Followers work with any account. Subscribers need a Twitch Affiliate or Partner channel; otherwise the bar says so.

### 💬 Comments, bits and paid subscriptions

Pick the metric **Comments** (YouTube, Twitch or Kick), **Bits** (Twitch) or **Paid subscriptions** (YouTube or Kick). The bar counts them from the live chat, the same way multi-chat reads it:

- **Comments**: every message with at least **Minimum characters per comment** (5 by default; leading and trailing spaces don't count, each emote or emoji counts as one character).
- **Bits**: the bits of every cheer in the chat. No extra Twitch permission is needed: the chat is read anonymously, so you don't have to reconnect your account.
- **Paid subscriptions**: YouTube channel memberships and Kick subscriptions. Each new one, each renewal and each gifted one adds 1 (a gift of 5 adds 5). YouTube and Kick don't publish a total of paid subscribers, so they are counted from the chat. On Twitch, **Subscribers** is already the paid total (read from Twitch's API); YouTube **Subscribers** are the free ones.
- Only what happens **while OBS is open** is counted. Switching a source to one of these metrics starts at 0; change **Current value** to start from another number (for example, your current number of members).
- Twitch reads the chat of the connected account; YouTube the live stream of the `@handle` (it waits while the channel is offline); Kick the chat of the channel you typed.

### 🟢 Kick

Pick **Kick** and type the channel name (or paste its kick.com URL). No Kick account, app or credentials are needed.

Metrics: **Followers** (readable at any time) and **Viewers** (shown while the channel is live; "Offline" otherwise). Paid subscribers are not offered: Kick does not publish them on this endpoint. The bar refreshes about every 20 seconds and waits longer (up to 5 minutes) if Kick limits or blocks requests.

> [!WARNING]
> Kick data comes from an **undocumented** public endpoint (`kick.com/api/v2/channels/<channel>`), the one Kick's own website uses. It is not part of Kick's official API, sits behind Cloudflare and may change or stop working at any time. If Kick blocks the request, the bar shows "Kick blocked the request" instead of a made-up value.

### 🎵 TikTok

Pick **TikTok** and type the creator's `@user` (or paste their tiktok.com URL). No TikTok account is needed.

- **Followers** (readable at any time) and **Viewers** (while live; "Offline" otherwise) come from tiktok.com, refreshed about every 30 seconds.
- **Likes** are the live stream's total, the number TikTok shows. They come from the live chat, so they appear with the first like and start again with each new live.
- **Comments** (with the same minimum length) and **Diamonds** are counted from the live chat while OBS is open. Each gift adds the diamonds it is worth (a gift of 5 diamonds sent 3 times adds 15); a gift combo counts once, when it ends.

> [!WARNING]
> TikTok publishes no API for this. Followers and viewers come from the endpoint tiktok.com's own website uses, and the live chat is the one its web player reads. TikTok requires that chat connection to be signed: the signature comes from **[Euler Stream](https://www.eulerstream.com)**, a free service with no account that receives the live room's ID and has a **daily limit of connections**. When it is reached, the bar says so and retries every 10 minutes. Any of this can change or stop working at any time.

## 🔄 Updates

- **Automatic.** When OBS starts, the plugin checks the latest release on GitHub, at most once a day. If there is a newer one, it shows a notice with the release notes and three choices: **Install on next restart**, **Later** or **Skip this version**.
- **Manual.** Use **Tools → AC Goal Bar: Check for updates**.
- **How it applies.** After **Install on next restart**, the package is downloaded from this repository's GitHub Releases and verified against the SHA-256 GitHub publishes. It is installed when you close OBS and is active the next time you open it. If any step fails, the previous version is put back.

> [!NOTE]
> Only an install made as in the instructions above (not inside the OBS program folder or from a distribution package) updates itself, and your user must be able to write to it. Otherwise the notice links to the release page for a manual download.

## ❓ FAQ

<details>
<summary><b>The bar says "Offline" or doesn't move on YouTube</b></summary>

YouTube likes and subscribers are read from your public `/@handle/live` page, so the channel must be live and the stream public. Check the `@handle` in the source properties.
</details>

<details>
<summary><b>Twitch subscribers don't show</b></summary>

Twitch only gives subscriber counts for Affiliate or Partner channels. Followers work for every channel.
</details>

<details>
<summary><b>Kick says "Kick blocked the request"</b></summary>

Kick's endpoint sits behind Cloudflare and sometimes refuses requests. The bar keeps the last value and retries with longer waits (up to 5 minutes).
</details>

<details>
<summary><b>macOS says the plugin is damaged or doesn't load it</b></summary>

Run the `xattr -dr com.apple.quarantine …` command from the install steps. The macOS package is for Apple Silicon only.
</details>

<details>
<summary><b>OBS says the plugin could not be loaded, or "Goal Bar" doesn't appear in the sources</b></summary>

1. Check your OBS version (**Help → About**): it must be 33 or later. On Linux, use the OBS from the official PPA; the `obs-studio` package that comes with the distribution is usually older and can't load this plugin.
2. Check the folder against the [install steps](#-install). The most common mistake is one folder too many or too few: on Windows the file must end up at `…\plugins\obs-goal-bar\bin\64bit\obs-goal-bar.dll`; on macOS the `.plugin` goes directly inside `plugins`.
3. On macOS, run the `xattr -dr com.apple.quarantine …` command from the install steps. The macOS package is for Apple Silicon only.
4. Open **Help → Log Files → View Current Log** and search for `obs-goal-bar`. If there is no `[obs-goal-bar] loaded` line, [open an issue](../../issues) with the lines that mention the plugin.
</details>

<details>
<summary><b>Comments or bits don't count</b></summary>

They are counted from the live chat only while OBS is open. Twitch needs the account connected in the source properties; YouTube needs the channel to be live with its chat on; on Kick and TikTok, check the channel or `@user` (TikTok also needs the creator to be live). The OBS log shows lines such as `[obs-goal-bar] twitch chat comments: live` or the error that stopped the chat.
</details>

## 🔐 Privacy

AC Goal Bar has no telemetry and no account of its own. It only connects to the services below: the platform each source uses, and GitHub for updates.

**What it connects to**

| Service | When | What for |
|---|---|---|
| **YouTube** (`www.youtube.com`) | A source uses YouTube | Reads the public `/@handle/live` page (likes and subscribers) and, for a comments goal, the public live chat. No sign-in, no API key |
| **Twitch** (`id.twitch.tv`, `api.twitch.tv`) | You connect Twitch | Sign-in with a code on twitch.tv/activate, then followers and subscribers of your channel through the official API |
| **Twitch chat** (`irc-ws.chat.twitch.tv`) | A Twitch source counts comments or bits | Reads your channel's chat anonymously and read-only (it never writes in it) |
| **Kick** (`kick.com`, `web.kick.com`, Kick's chat on `ws-*.pusher.com`) | A source uses Kick | Reads the channel's public data (followers, viewers) and, for a comments goal, its public chat. No account |
| **TikTok** (`www.tiktok.com`, TikTok's chat on `*.tiktok.com`) | A source uses TikTok | Reads the creator's public data (followers, whether they are live, viewers) and, for likes, comments or diamonds, the public live chat. No account |
| **Euler Stream** (`api.eulerstream.com`) | A TikTok source reads likes, comments or diamonds | Signs the connection to TikTok's live chat. It receives the live room's ID, not your `@user` or anything about you |
| **GitHub** (`api.github.com`, `github.com`) | When OBS starts (at most once a day) and when you check for updates | Looks for a newer release and, if you accept, downloads it (GitHub may serve the file from its download servers). The request carries the plugin version (`obs-goal-bar-updater/<version>`) |

The only things sent to these services are the requests themselves: your `@handle` or channel name to the platform you chose, your Twitch token to Twitch, and the TikTok live room's ID to Euler Stream.

**What it saves on your computer**

| What | Where |
|---|---|
| The source settings (title, platform, `@handle` or channel, metric, goal values, style, actions) | In the OBS scene collection, like any other source |
| Twitch sign-in: the refresh token and your Twitch user (id, login, display name, channel type) | In the system keychain under `com.alejox.obs-goal-bar` (macOS Keychain, Windows Credential Manager or the Linux Secret Service), never in plain text. The access token is kept only in memory. **Disconnect Twitch** in the source properties deletes them |
| Update settings (`update.json`: automatic check on or off, last check, skipped version), the result of the last update (`update-result.txt`) and a downloaded update waiting to be installed (`update/`) | In the plugin's OBS settings folder (`plugin_config/obs-goal-bar`) |

## 🧭 Status

Every release is tested inside OBS on macOS (Apple Silicon), Windows x64 and Linux x86_64, and the three packages are built, unit-tested and packaged in CI (GitHub Actions) from the same commit.

## 🐞 Report a problem

Open an [issue on GitHub](../../issues) with:

- your system (macOS, Windows or Linux, and its version), your OBS version and the AC Goal Bar version (**Tools → AC Goal Bar: Check for updates** shows it);
- what you did and what you expected;
- the lines that mention `obs-goal-bar` in **Help → Log Files → View Current Log**.

## 🛠️ Build from source

<details>
<summary><b>Build and tests</b></summary>

macOS: macOS 13 or later on Apple Silicon, Xcode and CMake 3.28 or later.

```sh
cmake --preset macos
cmake --build --preset macos
```

The bundle is written to `build_macos/RelWithDebInfo/obs-goal-bar.plugin`. Windows and Linux are built by `.github/workflows/build.yml`.

The core depends on neither OBS nor Qt, and its tests build with plain CMake:

```sh
cmake -S tests -B build_tests
cmake --build build_tests
ctest --test-dir build_tests --output-on-failure
```
</details>

## ☕ Support

AC Goal Bar is free and will stay free. If it saves you time on your streams, you can [buy me a coffee on Ko-fi](https://ko-fi.com/alejoxcode): it pays for development hours and the next features. The plugin never asks on its own; the link is the last button in the Goal Bar source's Properties.

## 🤖 How this plugin is made

AC Goal Bar is developed with the help of an AI coding assistant (Anthropic Claude, via Claude Code), directed by the maintainer: a part of the code was written with it. AI was used to write and modify the C++ plugin code and its tests, the build and release workflows, and the documentation, including this README. Alejandro (Alejoxgaming) designs the features, reviews the changes, tests every release in OBS on his own streams on Windows, macOS and Linux, decides what ships and maintains the project.

If you find a bug, please [open an issue](../../issues): every report is read and answered by a person.

## 📄 License

GPL-2.0 or later, like every plugin that links against libobs — see [LICENSE](LICENSE).

AC Goal Bar is an independent, third-party plugin for OBS Studio; it is not affiliated with or endorsed by the OBS Project, YouTube, Twitch, Kick, TikTok or Euler Stream. The "GTA 6 (Vice City)" styles are an original look inspired by the game's colors; they use no Rockstar Games artwork or logos, and AC Goal Bar is not affiliated with Rockstar Games or Take-Two Interactive. All trademarks belong to their owners.
