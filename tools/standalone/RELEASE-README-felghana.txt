DioramaEngine — Ys: The Oath in Felghana, standalone (nightly build, unsigned)
===============================================================================

diorama-standalone-felghana.exe runs Ys: The Oath in Felghana with NONE of the original game's code. It reads only the
DATA of your own copy (the data sections of ysf_win_dx9.exe and the archives in release\); every instruction it executes
is the open-source port (https://github.com/Francesco149/DioramaEngine). It contains no game assets: you need your own
copy of the game.

Supported game: the Steam release of Ys: The Oath in Felghana (app 207320), ysf_win_dx9.exe of 2020-02-19, 1,782,784
bytes, sha256 94e33171740a94896fffde4c20a9c6c3ea43de69aa7fdf0b69a69e2002f7d393. Any other file is refused with a message
(ysf_win.exe, the Direct3D 8 version in the same folder, is not the one).

Install
-------
1. Copy diorama-standalone-felghana.exe into your game folder, beside ysf_win_dx9.exe
   (Steam: right-click Ys: The Oath in Felghana > Manage > Browse local files; usually
   C:\Program Files (x86)\Steam\steamapps\common\Ys The Oath in Felghana\).
2. Run diorama-standalone-felghana.exe.
A PC on which the original game already runs needs nothing more. If a box says that d3dx9_43.dll is missing, start the
original once from Steam, which installs it, or install Microsoft's "DirectX End-User Runtimes (June 2010)".

For Ys VI there is a program of its own, diorama-standalone.exe; each refuses the other game with a message.

Elsewhere: run it with the path of your ysf_win_dx9.exe (or of its folder) as its argument, or put a file
diorama-standalone-felghana.ini beside it containing one line:   exe=C:\path\to\the game\ysf_win_dx9.exe

Settings and saves are the game's own: the same ysf_win.ini and save files the original uses. They are in your user
folder under Saved Games\FALCOM\ysf_win (or in the game folder's user\ when common.ini says UserProfileHere=1).
Without a settings file the game starts in full screen; Alt+Enter switches to a window. Change settings with the game's own
config_dx9.exe. Keep backups of your saves while this is a nightly.

Log
---
diorama-standalone\rhost.log in the game folder (or %LOCALAPPDATA%\DioramaEngine\standalone-felghana when the game folder
is not writable), with standalone_audit.txt: the proof the run took only data from your exe (every byte range copied, the
code range all INT3 but the entry jumps into the port, verdict OK).

If the game reaches a part of the original code the port does not cover yet, it stops with a message naming the
address ("the game reached retail code at …"). Please report it with the log.

Not done yet
------------
- Steam / GOG Galaxy integration (achievements, leaderboards, cloud saves, Steam's language setting): the product hides
  steam_api.dll / Galaxy.dll from the game and runs the original's own no-Steam path. Saves are the local files only.
- The port is verified play by play (the test corpus): the story up to the last boss, the last boss and the ending as
  single scenes, the menus, shops, time attack. What no play has reached may stop as above, or differ.
- Tried on Windows 11 beside the original (2026-12-24: start, movies, first fight, saving, loading, full screen); long sessions only
  under Wine so far, a gamepad not at all.
