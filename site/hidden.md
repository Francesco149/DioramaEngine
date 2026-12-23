<!-- The page "Hidden" until docs/findings/hidden-content.md exists; same form. -->
## The shop could sell by the dozen
game: vi
kind: unused
The box that asks "buy this?" has a second form: a count with "(1-N)" and the price multiplied by it. Nothing in the program ever asks for it, so every item is bought one at a time.
proof: quirk 68; no instruction writes the value 5 into the box's mode.

## A map with a transition nobody sees
game: vi
kind: leftover
The test map S_9000 is still in the archives, and it is the only one that uses a special transition between two pictures, 2.5 KB of drawing code. No exit and no script of a map you can reach leads there.
proof: docs/findings/unreached.md, class T; script function 225.

## S_HIDDEN0, a map without a door
game: vi
kind: leftover
Its scripts use a moving light effect and a sound function that no other script uses. No exit, no script and no text in the program leads to it.
proof: docs/findings/unreached.md, functions 0x443e10 and 0x491190.

## Test textures with Japanese names
game: vi
kind: leftover
The map S_HIDDEN2 holds twelve textures named TEST in Japanese, among them "ground" and "wall". On a Western Windows eight of them cannot even be found, because the game upper-cases the names by the system's own alphabet.
proof: quirk 1.

## Eight states of a monster, made for nobody
game: vi
kind: cut
The monsters M130, M410 and M500 have their own behaviour in the program, but no map, no script and no other monster ever puts them into the world. Five more states belong to no monster at all.
proof: docs/findings/unreached.md, class S; the walk over every map's monster list.

## A moth in a hundred
game: vi
kind: hidden
On Grave Road one of the swooping nest-builders drops a moth of its own kind about once in a hundred times. No map lists it.
proof: the recorded play enemy-rare-moth; 0x463c50.

## The film decoder asks for DivX first
game: vi
kind: leftover
Before each film the game asks its own decoder file for a class called "divx". The file that ships only knows "xvid", so the first request always fails and the second is taken.
proof: 0x426640; docs/findings/unreached.md, functions 0x426380 and 0x426520.

## An empty collision file
game: vi
kind: leftover
The water collision of map S_9021 is 92,562 zeros. Were the map ever loaded, the game would stop with "Archive is corrupt". All other 13,951 packed files are sound.
proof: quirk 2.

## Error messages for a desktop mascot
game: vi
kind: hidden
With SSTPEnable=1 in the settings file, a crash message is also sent to a "ghost", one of the little characters that lived on Japanese desktops around 2003. The program looks for one called "sakura".
proof: quirk 88; the recorded play error-bgmdef-sstp.

## A dictionary for the game's texts
game: vi
kind: hidden
The settings file accepts a word list, TextFilter_Dictionary, and the game then replaces those words in everything it shows. The config tool only ever writes it empty.
proof: the recorded play ini-dictionary; 0x4486f0, 0x447270.

## The two fights behind the Time Attack
game: f
kind: hidden
Berhardt, once Boss Rush is finished, and the Black Pikkard, after a clear on Inferno, are fought only from the title's Time Attack menu. Their maps are called S_TEST0 and S_TEST1 in the archives. We have not recorded either fight yet.
proof: docs/game-ysf/bosses.md; the scene list's names. The unlock conditions are from a guide, not checked by us.

## Skies over maps you never visit
game: f
kind: leftover
Three maps have a record for the drawn sky: S_BATTLE0, S_HIDDEN0 and S_TEST5. The story passes through none of them, so the sky code never runs in a normal game.
proof: docs/game-ysf/unrun.md, area sky.
