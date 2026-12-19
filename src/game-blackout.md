# game-blackout

[game-blackout](game-blackout) is a shell script for Linux that runs a game with chosen Philips Hue
lights off and every screen but the game's covered in black, and puts both back when the game
quits. It works with any game, Dead Space included, and only on KDE Plasma 6 on Wayland. It is
not part of the mod and is not used on Windows, where the mod's `BlackOutOtherScreens` in
`DeadSpaceFixes.ini` covers the other screens in black instead, with no lights. See
[changes.md](changes.md#blackoutotherscreens).

It needs `layer-shell-qt`, `qt6-declarative`, `libkscreen`, `jq`, `curl`, `util-linux` and
`systemd`, as Arch Linux names the packages. The lights need a Hue bridge on the same network;
without one, only the screens go black.

## Installing

```bash
curl -fsSLo ~/.local/bin/game-blackout \
  https://raw.githubusercontent.com/zululima/dead-space/main/src/game-blackout && \
  chmod 755 ~/.local/bin/game-blackout
```

For the lights, the bridge gives a key once its link button is pressed. Press the button, then
run this with the bridge's address in place of "BRIDGE_ADDRESS". The key is the `username` in the
answer:

```bash
curl -s -X POST http://"BRIDGE_ADDRESS"/api -d '{"devicetype":"game-blackout"}'
```

This lists the bridge's lights by number and name:

```bash
curl -s http://"BRIDGE_ADDRESS"/api/"PASTE_KEY_HERE"/lights | \
  jq -r 'to_entries[] | "\(.key) \(.value.name)"'
```

Then put the address, the key and the numbers of the lights to turn off in
`~/.config/game-blackout/env`:

```text
HUE_BRIDGE="BRIDGE_ADDRESS"
HUE_KEY="PASTE_KEY_HERE"
GAME_BLACKOUT_LIGHTS="1 2"
```

## Using it

Put this in the game's launch options in Steam, with your home folder in place of `/home/you`:

```text
/home/you/.local/bin/game-blackout %command%
```

The game's screen is the primary one in Plasma's display settings. To black out every screen but
another one, put `GAME_BLACKOUT_OUTPUT=` and its name, such as `DP-2`, in front of the launch
options. `kscreen-doctor -o` lists the names.

This shows what it would switch, without switching anything:

```bash
~/.local/bin/game-blackout --dry-run true
```

A light that was off or did not answer stays as it was. Should game-blackout be killed before the
game quits, this turns the lights it turned off back on:

```bash
~/.local/bin/game-blackout --restore
```

Each switch goes to the system journal:

```bash
journalctl -t game-blackout -n 20
```
