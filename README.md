![LineSkip: skip one line of a cutscene, not the whole cutscene](images/lineskip-cover.jpg)

# LineSkip

**A mod for Red Dead Redemption 1 on PC that skips one line of a cutscene at a time, instead of the whole cutscene.**

> **Beta, version 0.2.1.** Seen working in the game: line after line skipped in a cutscene, with the voices carrying on each time. Only one cutscene has been tried so far, so another one could still freeze or look wrong for a moment. Back up your saves, and please report what you find.

**[Download the latest version](../../releases/latest)**

For single player, made for the Steam version of the game.

## What it does

The game only lets you skip a cutscene completely. With LineSkip, one press skips just the line being spoken.

- The scene jumps to the next line, and the voices carry on from there.
- Long moments without talking are never skipped.
- A press just as a line ends does nothing, so you never lose the next line by accident.
- The game's own skip still works, so you can still skip a whole scene.
- A small hint in the bottom right corner says "Skip line" with the button. It shows when a scene starts and after any press, and only while there is a line to skip.

It works with the full cutscenes of the game, not with people talking while you ride or walk.

*The picture on this page is an illustration, not a screenshot.*

## Install

**Back up your saved games first.**

1. **Install RedHook 0.8.** It is free and this mod needs it. Get it from [the RedHook page](https://rdr2mods.com/files/file/473-redhook-scripthook) and follow the instructions there.
2. **Open your game folder**, the one with `RDR.exe` in it. In Steam: right-click the game, then *Manage* > *Browse local files*.
3. **Copy `LineSkip.red` and `LineSkip.ini` into that folder**, next to `RDR.exe`.

Then start the game as usual.

## Controls

| What it does | Keyboard | Controller |
|---|---|---|
| Skip the current line | Right arrow | RB |

## Settings

The settings are in `LineSkip.ini`, next to `RDR.exe`. Close the game, open the file in Notepad, change what you want, save it, and start the game again.

| Setting | What it does |
|---|---|
| `ControllerButton` | The controller button: 512 = RB, 256 = LB, 8 = d-pad right |
| `Key` | The key, as a Windows key code (39 = right arrow) |
| `Hint` | 1 = show the hint when a scene starts and after any press, 2 = always, 0 = never |

## Uninstall

Close the game and delete every file in the game folder whose name starts with `LineSkip`. Leave RedHook in place if other mods use it.

## Questions and known limits

**Nothing happens when I press the button.**
The mod only works with the version of the game it knows, and does nothing in any other. `LineSkip.log`, in the game folder, says which it is.

**Does it work in Undead Nightmare?**
Unknown. This has not been tested.

**Something is wrong. How do I report it?**
Open an issue on this page. Say which cutscene it was and attach `LineSkip.log`. Have a look through the file before you post it.

## See also

- [MapMarkers](https://github.com/DiogoAlmMarques/rdr1-mapmarkers): treasures, hideouts, Strangers and more on the map.
- [AutoLoot](https://github.com/DiogoAlmMarques/rdr1-autoloot): loots bodies and picks plants when you go near them.

## Build from source

Only needed if you want to change the mod yourself.

1. Install Visual Studio 2022 Build Tools with the *Desktop development with C++* workload.
2. Get the MIT-licensed [RedHook SDK](https://github.com/K3rhos/RedHookSDK) by K3rhos.
3. Run `powershell -ExecutionPolicy Bypass -File build.ps1 -Sdk path\to\RedHookSDK`. The finished mod is in the `out` folder.

## Credits

- **K3rhos** for RedHook and the RedHook SDK
- Mod by **Diogo Marques**, with code and pictures made with the help of AI

## Licence

[MIT](LICENSE). RedHook is a separate download with its own terms.

This project is not affiliated with Rockstar Games or Take-Two. All trademarks belong to their owners. No game files are included.
