DioramaEngine — Ys VI: The Ark of Napishtim, standalone (nightly build, unsigned)
=================================================================================

diorama-standalone.exe runs Ys VI with NONE of the original game's code. It reads only the DATA of your own copy
(the data sections of ys6_win_dx9.exe and the archives in release\); every instruction it executes is the open-source
port (https://github.com/Francesco149/DioramaEngine). It contains no game assets: you need your own copy of the game.

Supported game: the Steam release of Ys VI: The Ark of Napishtim (app 312540), ys6_win_dx9.exe, 1,510,400 bytes,
sha256 8f759b0238796d5eb978c2dd347b711ea9ac4087bde9e67732a01445e116b7ef. Any other file is refused with a message.

Install
-------
1. Copy diorama-standalone.exe into your game folder, beside ys6_win_dx9.exe
   (Steam: right-click Ys VI > Manage > Browse local files; usually
   C:\Program Files (x86)\Steam\steamapps\common\Ys VI\).
2. Run diorama-standalone.exe.
A PC on which the original game already runs needs nothing more. If a box says that d3dx9_43.dll is missing, start the
original once from Steam, which installs it, or install Microsoft's "DirectX End-User Runtimes (June 2010)".

For Ys: The Oath in Felghana there is a program of its own, diorama-standalone-felghana.exe (when a nightly has it); each
refuses the other game with a message.

Elsewhere: run it with the path of your ys6_win_dx9.exe (or of its folder) as its argument, or put a file
diorama-standalone.ini beside it containing one line:   exe=C:\path\to\Ys VI\ys6_win_dx9.exe

Settings and saves are the game's own: the same ys6_win.ini and save files the original uses. They are in your user
folder under Saved Games\FALCOM\ys6_win (or in the game folder's user\ when common.ini says UserProfileHere=1).
Without a settings file the game starts in full screen; Alt+Enter switches to a window. Change settings with the game's own
config_dx9.exe. Keep backups of your saves while this is a nightly.

Log
---
diorama-standalone\rhost.log in the game folder (or %LOCALAPPDATA%\DioramaEngine\standalone when the game folder is not
writable), with standalone_audit.txt: the proof the run took only data from your exe (every byte range copied, the
code range all INT3 but the entry jumps into the port, verdict OK).

If the game reaches a part of the original code the port does not cover yet, it stops with a message naming the
address ("the game reached retail code at …"). Please report it with the log.

Not done yet
------------
- Steam / GOG Galaxy integration (achievements, Steam's language setting): the product hides steam_api.dll /
  Galaxy.dll from the game and runs the original's own no-Steam path.
- The port is verified scenario by scenario (the test corpus); content beyond it may stop as above.
