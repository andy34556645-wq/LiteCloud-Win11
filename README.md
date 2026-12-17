# LiteCloud-Win11

Open-source starter for a Windows game host and low-resource Android client. This first milestone provides a Windows game catalog/launcher restricted to a configured directory, authenticated keyboard controls, a PWA shell, an Android WebView wrapper, a WebAssembly YUV conversion primitive, and GitHub Actions builds.

> **Scope and safety:** this is not yet a cloud-gaming/streaming product. It does not capture the desktop, encode H.264, transport video with WebRTC, or provide a virtual XInput device. The client clearly reports that streaming is unavailable. It does not promise compatibility with every game, sub-80 MB RAM use, no queues, or a particular latency. The remote API is bearer-token authenticated; keep it behind a trusted VPN/TLS reverse proxy and never expose its plain-HTTP listener directly to the internet. Game launch is limited to `.exe` files under the configured games directory; arbitrary shell commands and arbitrary executable paths are not accepted.

## Layout

```text
LiteCloud-Win11/
├── .github/workflows/build.yml
├── android/
│   ├── app/src/main/AndroidManifest.xml
│   ├── app/src/main/java/io/litecloud/MainActivity.java
│   ├── app/build.gradle
│   ├── build.gradle
│   └── settings.gradle
├── client/
│   ├── index.html
│   ├── manifest.webmanifest
│   ├── service-worker.js
│   ├── touch_controls.js
│   └── wasm/fast_yuv.c
├── server/
│   ├── CMakeLists.txt
│   ├── include/game_launcher.hpp
│   └── src/{fast_yuv.asm,game_launcher.cpp,main_server.cpp}
└── Makefile
```

## Build

GitHub Actions runs on pushes, pull requests, and version tags. It builds the Windows x64 server, the standalone WebAssembly conversion module, and the Android APK. Tagged builds publish downloadable assets to a GitHub Release.

The Makefile targets require the relevant toolchains:

```sh
make server   # Windows x64, CMake + MSVC + NASM
make wasm     # Emscripten
make android  # Gradle + Android SDK
make all      # all three targets
```

## Run the host

1. Put trusted game executables under `C:\Games` (or another configured root).
2. Set `LITECLOUD_TOKEN` to a random secret of at least 32 characters.
3. Run `litecloud-server.exe --games-root C:\Games --port 8080` from the project directory. The server binds to loopback by default.
4. For a phone on another device, use a private VPN or a TLS-terminating reverse proxy. Only then opt into LAN binding with `--listen-lan`; firewall access should be limited to trusted clients.
5. Open the protected web UI through that secure proxy/VPN URL, enter the token, and select a listed game. The API does not provide video yet.

The Android wrapper accepts an HTTPS host URL and loads its web UI. The web client stores the bearer token in browser local storage; use it only on a trusted device.

## Dependencies and limitations

The server fetches pinned cpp-httplib 0.18.3 and nlohmann/json 3.11.3 with CMake FetchContent during CI. Games may reject synthetic input, require launch arguments, anti-cheat compatibility, or elevated permissions; none are bypassed. Stopping a game terminates only the process started by this service. The included NASM and WebAssembly color conversion routines are primitives, not an integrated capture/encode pipeline.

Contributions welcome for a separately reviewed capture and WebRTC implementation, TLS deployment, hardware-codec negotiation, virtual controller support, and device/game compatibility testing.