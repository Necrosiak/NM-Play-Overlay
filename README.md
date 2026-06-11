# NM-Play Overlay

> **Tesla overlay for Nintendo Switch CFW**
> Shows NM-Play lobbies and online players directly on your Switch — no PC needed.
> Part of the [NetworkMemories](https://network-memories.com) project.

## What is this?

A Tesla overlay that connects to the NM-Play API and displays:
- Active lobbies per platform
- Players online count
- Server status

Open with the Tesla menu combo (L + R + DPad-Down or ZL + ZR + DPad-Down depending on your config).

## Requirements

- Atmosphere CFW (1.11.1+)
- Tesla menu (nx-ovlloader + Tesla-Menu installed)
- Internet connection on Switch

## Installation

1. Download `ovl-nm-play.ovl` from [Releases](https://github.com/Necrosiak/NM-Play-Overlay/releases)
2. Copy to `sd:/switch/.overlays/ovl-nm-play.ovl`
3. Open Tesla menu and select NM-Play

## Controls

| Button | Action |
|--------|--------|
| R | Refresh lobbies |
| B | Close overlay |

## Build from source

### Requirements
- devkitPro (devkitA64)
- libnx
- libcurl (via devkitPro portlibs)

### Build
```bash
# Install dependencies
dkp-pacman -S switch-curl switch-mbedtls

# Clone libtesla
git clone https://github.com/WerWolv/libtesla lib/libtesla

# Build
make

# Output: ovl-nm-play.ovl
```

## Self-hosting

By default this overlay points to `localhost`. To point to your own NM-Play server:

```bash
make NM_API_HOST=your-server.com NM_API_PORT=18090
```

## Credits

| Who | What |
|-----|------|
| [WerWolv](https://github.com/WerWolv) | libtesla & Tesla menu |
| **Nekyron / NetworkMemories** | NM-Play overlay |

## License

GPLv2