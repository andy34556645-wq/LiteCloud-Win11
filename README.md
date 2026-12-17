# LiteCloud-Win11

Open-source starter for a Windows game host and low-resource Android client. This milestone provides an authenticated, directory-limited Windows game launcher, a PWA shell, an Android WebView wrapper, a WebAssembly YUV primitive, a private Codespaces preview/API relay, and Windows/Android builds.

> **Scope:** this is not yet a full cloud-gaming product. It does not capture the desktop, encode or transport H.264/WebRTC video, or provide a virtual XInput device. It cannot guarantee compatibility with every game, less than 70 MB RAM, zero queues, or a particular latency. The Android target is only an APK build target; hardware/device measurements are not yet available.

## Codespaces from Android

1. Open the repository in GitHub Codespaces from Chrome and wait for port 8000 to open the PWA preview. The devcontainer installs GCC/G++, NASM, make, Python, networking tools, CMake and Emscripten; `postStartCommand` builds the WASM helper and starts the web client (8000) and API relay (8080).
2. Keep both Codespaces forwarded ports **Private**. Do not expose the launcher API as a public unauthenticated service.
3. Configure the Codespaces secret `LITECLOUD_WINDOWS_URL` with the HTTPS origin of an authenticated tunnel that reaches the Windows host's loopback `127.0.0.1:8080`. Configure `LITECLOUD_TOKEN` as a secret shared with that host. The relay has a fixed HTTPS upstream, accepts only the game's API routes, and forwards the bearer token; it does not accept a URL from requests.
4. From the PWA, connect to the detected Codespaces API URL. For direct use of a Windows tunnel URL, the Windows process must allow the exact Codespaces web origin via `LITECLOUD_ALLOWED_ORIGIN`.

Codespaces is a Linux development container, not a Windows 11 GPU VM. It cannot run Windows games or supply a GPU. The Windows VM remains a separate host and needs its own GPU; the tunnel provider and credentials are configured by the VM owner and are not created by this repository.

## Windows host

Build the Windows x64 server from the release bundle or with the Windows Actions artifact. Set `LITECLOUD_TOKEN` to a random secret of at least 32 characters, then run `server/setup_win11.bat` (or launch the executable with `--games-root C:\Games --port 8080`). The host listens on loopback by default. Configure an authenticated outbound HTTPS tunnel to `http://127.0.0.1:8080`; no public inbound firewall rule is required. The launcher scans `.exe` files under `C:\Games` when the authenticated catalog is requested and never executes arbitrary shell commands.

The `LITECLOUD_ALLOWED_ORIGIN` setting is optional and must be one exact HTTPS origin (no wildcard or path). It is only needed when the browser calls the Windows tunnel directly rather than using the Codespaces relay.

## Build targets

```sh
make server    # Windows x64: CMake, MSVC and NASM
make wasm      # Emscripten
make android   # Gradle + Android SDK
make codespace # WASM helper + Python proxy syntax check
```

GitHub Actions builds Windows x64, WASM and Android assets. Tagged builds publish assets to Releases. The server fetches pinned cpp-httplib 0.18.3 and nlohmann/json 3.11.3 through CMake FetchContent.
