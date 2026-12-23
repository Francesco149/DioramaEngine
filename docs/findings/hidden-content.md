# Hidden, cut and unused content

Ys VI: The Ark of Napishtim and Ys: The Oath in Felghana, the Steam releases. The pictures are the original program's, running (`tools/farm/farm.py scen --real`), with a value in
memory or in a copy of a save changed as the entry says. "Named nowhere" = searched in the exe and in every script, table, exit list and model of the archives
(`tools/formats/reach.py` for Ys VI's map graph, `tools/formats/unused.py`, a search for the map names in both games; names a program could build from numbers are said where they matter).
Fans' earlier finds are linked where we found them, mostly The Cutting Room Floor (TCRF); our search for them was short.

## The developers' event menu is still in Ys VI, translated
game: vi
kind: hidden
pic: vi-dev-menu.jpg, vi-boss-menu.jpg

The first map of a new game, the beach at night, starts by looking at one switch. If it is on, the story does not begin: a menu opens, "Select a choice", with "Start from the beginning", Main 1 to 6, Quatera Sub, Rimorge Sub, Tres Mares Sub, Enemy Balance and Boss Balance. Behind them lie further menus with story scenes by name: "*Isha flees 1", "*Ord at the broken bridge", "*Receiving blue emelas sword".

Nothing in the game turns that switch on. We turned it on in memory while a new game was starting, and the menu came up at once. It was translated into English with the rest, although no player should ever see it. Since then we have started every row of every list, 139 of them, in the original and in our port, and both did the same. Boss Balance names its fights in plain words, among them "Flower", "Bee", "Slime Boss" and "Door", and drops Adol in the boss's room; Enemy Balance does the same for eleven regions, with Adol's strength set to suit.

To see it: hold the 32-bit value at `0x579c24` at 1 while you start a new game. TCRF's pages on the game do not mention the menu.

proof: `MAP\S_05\S_0551\S_0551.XSO` 0:12 tests flag 87 (flags at 0x579ac8, so 0x579c24); rows = its funcid 85 calls. No script sets flag 87 (funcid 155 over all .XSO) and no instruction refers to 0x579c24 (`data_xrefs.tsv`). Run: `newgame-intro` cut at 560, poke `579c24=1` from 549, picture at 1100; Boss Balance > Napishtim and Enemy Balance > Ruins of Lost Time, pictures at 1240 to 2399.

## Felghana has one too, with a boss test and "Event Skip"
game: f
kind: hidden
pic: f-dev-menu.jpg, f-boss-test.jpg

The same trick is in The Oath in Felghana, on the island road by night where the game begins. "Please make your selection:" offers the Prologue, the six main parts by name (Tigray Quarry, Illburns Ruins, Abandoned Mine ..), the Epilogue, General Messaging, Escort Event, Boss Test, "*Event Skip" and "*Return to title screen".

The pages behind it list the story scene by scene. Boss Test has fifteen rows, from "* Dularn 1" to "* Galbalan", and its scripts set Adol's level to suit. Escort Event offers both escort missions, General Messaging the townspeople's talk at fourteen points of the story.

To see it: hold the 32-bit value at `0x5c5640` at 1 while a new game starts. In our run Boss Test > Galbalan began the last fight at once, with 342 HP. "*Event Skip" set two switches and went on with the opening. We have since started every row of every page, 118 of them, in the original and in our port, and both did the same. The Epilogue's last rows run on to the credits and the title.

proof: `MAP\S_11\S_1112\S_1112.XSO` 0:19 tests flag 108 (flags at 0x5c5490, so 0x5c5640); no .XSO sets it, no instruction refers to the address. Sub-menus `MAIN1`, `BOSSBALLANCE`, `GENERALMESS`, `GUARD_EVENT`. Levels: funcids 240 / 241, called by 32 scripts, among them `S_1112`'s boss rows (`ysf-script-funcs.md`). Run: `newgame-boot` cut at 650, poke `5c5640=1` from 481, picture at 1190; Boss Test > Galbalan at 1700; `SKIPPLO.XSO` sets flags 191 and 171.

## The prologue that was meant to be played: Adol and Dogi below deck
game: vi
kind: cut
pic: vi-prologue.jpg, vi-ship.jpg

A whole opening told with the game's own figures is on the disc and never runs. Adol and Dogi sit locked in the hold of the pirate ship. Dogi wonders where they are heading; Terra turns up ("if you jump off this ship now, you're just gonna end up as food for the sharks"), then Captain Ladoc, who asks them to help him cross the Great Vortex: "Your eyes lit up the second you heard the words 'Great Vortex.'"

The next scene is on deck, when the Romun fleet attacks: "Pull up the anchor!" The game lists these rooms as "OP Pirate Outside", "OP Pirate Hall" and "OP Pirate Corridor". They were translated for the English release. Of the three, the hall is an empty black room now.

The first picture is that scene running. The second is one of two more ships in the test maps, "Pirate Unrestored" and "Pirate Restored". TCRF notes that the publisher's blog once mentioned an unused scene and that its place is not known; this may be it, but we have not found that post.

proof: maps 123 to 125 of `SCENELIST.SL` (`s_4510`, `s_4515`, `s_4516`) are named only by each other's exits and `PROLOG*.XSO`: a closed ring (`reach.py`). Text `S_4516\PROLOG.XSO`, `S_4510\PROLOG.XSO`. Run: leg-08's save with map index 125 (file offset 0x118), frame 1100; the ship: map 220.

## .. and the admiral's scene that followed it
game: vi
kind: cut
pic: vi-flagship.jpg

The deck scene hands over to a cabin on the Romun flagship. Admiral Agares gloats, "Not so mighty now, are you, One-Eyed Ladoc?", and dreams of a seat in the senate, then of the Imperial throne. He leaves because "it's almost time to give Elizabeth her food". Ernst waits until he is gone: "There is only one man in this world fit to open the great Ark... and that is the man chosen by the Black Key itself."

So the story would have shown Ernst's plan before Adol even wakes up on the beach. The scene's last command goes to exactly that beach, the first map of the game as it is. The room's file number, 9030, is in the block of the test maps; its name in the list is "Romun Ship".

proof: `MAP\S_90\S_9030\PROLOG.XSO`, last call funcid 56 to `s_05\s_0551\`; `s_9030` is named only by `S_4510\PROLOG.XSO`. The first line of the text is in no other script. Run: map index 222, frame 1100.

## Kiiro, the girl behind the jumping puzzle
game: vi
kind: hidden
pic: vi-kiiro.jpg, vi-kiiro-map.jpg

Map 225 has "???" for a name. It is a foggy green gorge with four monsters, one of them with 7,610 HP, and two moving platforms. At its far end, against all reason, is a Japanese room with straw mats and a Falcom poster on the wall, and in it stands a girl who is nowhere else in the game. She plays the frightened victim ("What are you doing in my house?"), then drops the act: "What kind of a man does nothing when there's a super sexy girl acting all bashful and flustered in front of him?"

As a reward she will answer one of three questions: "1) Why is Olha the strongest character? 2) Why is Geis actually the protagonist? 3) Why is Ur actually a pretty girl?" Adol, as ever, says nothing, and she sends him home: "I'm starting to feel really stupid." Her 41 lines were all translated.

Her figure and her name are known from [TCRF](https://tcrf.net/Ys_VI:_The_Ark_of_Napishtim_(Windows)). The scripts call her Kiiro, "yellow". The game itself calls her something else: over her words stands "Bikini Olha". We set Adol down in front of her door and spoke to her; the later lines we read in the script.

proof: `S_9100.XSO` places kind 162 at z = 84; `TALKKIIRO.XSO`, strings 0 to 40; `S_9100.SCT`: M280, M450, M100, M530. `s_9100` is named only by the scene list, kind 162 by no other script or cast file. `CASTINFO.DAT` kind 162 = "Bikini Olha". Runs: map index 225, frame 1455; Adol's position (0x30002ff4, 0x30002ff8) set to 4, 80 at 860, talk at 1700.

## Ys VI can have its old Wing of Alma back
game: vi
kind: hidden
pic: vi-old-wing.jpg

In the PC release the Wing of Alma opens a map, and you fly to any monument you have touched. The game still knows another Wing. With one line in its settings file there is no map: Adol lands back at the entrance of the dungeon he is in.

We used the Wing at the same spot deep in the Ruined City of Kishgal, once with each setting. On the left the map we know, on the right the arrival at the entrance.

To see it: `OldAlmaWing=1` under `[game]` in `ys6_win.ini`. The configuration tool knows the line, but we found no box for it there. A [Chinese page](https://www.233leyuan.com/post-detail/2037243275897237504) gives the same tip and says this was how the Wing worked in the Chinese release.

proof: 0x578c0c, read in `0x411910` (item 57) and by the script functions 245 / 246 (`0x491660`), which then take the map record's own return place (+0x84). Runs: `leg-14` with `OldAlmaWing` 0 and 1, picture at 52400: map 50 to 95 (chosen), map 50 to 40 (entrance).

## Take one small file away, and two difficulties are gone
game: f
kind: hidden
pic: f-data-no.jpg

Beside the big archives in the `release` folder lies a file of one kilobyte, `data.no`. Whenever the title screen opens, the game looks whether it is there. If not, Very Easy and Inferno vanish from the list, and from the ranking above it.

What the file contains does not matter: the game opens it and closes it again. An empty file of that name should do as well, though we did not try one. It looks like the mark of an update that brought the two difficulties; that is our guess.

To see it: rename `release\data.no` and start a new game.

proof: `0x4bfd30`, the only user of the string "Release\data.no": fopen, fclose, a flag in the title window. Runs: a fresh profile with all clears in the ini, with and without the file, New Game at 680.

## Very Easy has a ghost to come back to
game: f
kind: hidden
pic: f-help-keys.jpg

On Very Easy small print stands at the top right of the screen, and it is worth reading. On eighteen maps with nasty jumps, in the mine, the ruins, the castle and on the last island, F12 leaves a pale copy of Adol where he stands. Press F12 again and he is back at that spot, with the HP he has now. F11 takes the copy away.

"No-Fall (F1)", on Easy and Very Easy, is a safety net for a single fall. Switch it on, and the next drop into a pit puts you back at the start of the same map instead of on the floor below. Then it switches itself off. We found no guide that explains these keys.

proof: `0x408c70` (F1: 0x5c5644 = 1; F11, F12: 0x5c5738 and 0x5c5734), the list of 18 maps in `0x4220d0` (`S_2502` `2509` `2510` `3101` `3106` `5005` `5105` `5010` `5110` `5301` `5302` `5401` to `5404` `6101` `6105` `6106`), the pit exits in `0x41f740`, No-Fall back to 0 in `0x422730`. Run: `very-easy-keys` (a Normal save set to Very Easy; Adol put over the pit in memory). The picture: `S_2502`, the same way.

## Farracyat, the one Farighva in 256
game: f
kind: hidden
pic: f-farracyat.jpg

In the west wing of Valestein Castle you fight the Farighva, the one that is so quick to escape. Each time the game creates one, it rolls a die with 256 sides. On one of them something else stands there: Farracyat, with a blue helmet, long blond hair and ringed weapons in both hands.

It is one level higher than the Farighva, 35 instead of 34, moves the same way, and carries far more. It drops up to four large sums of gold (75 percent each) and two still larger ones (50 percent each), and has a 15 percent chance each of an Illusion Mirror and an Amulet, before any bonus. The character log has no page for it, so the game never tells you what you met, and a short search on the web found no one who had.

We have not waited for one in play. The picture is from a test room of the developers, the only place where it always stands. We sent the thirteen other monsters away.

proof: `0x42d730`: kind 166 (`CAST_M800`) with `rand & 0xff` = 0 becomes 174 (`CAST_M880`), port `src/ysf/acttick.c`. Farighva: `.SCT` of `S_5103` to `5106`, `5108` to `5110`, `S_5500`. `ENEMYINFO.DAT` rows 70 and 78 (item +0x50, chance +0x70, level +0xE8). `CAST_M880` is named only by `S_9007.SCT`. Run: leg-31's save No.42 with map index 238 (file offset 0x120), the others moved off in memory at 850, picture at 862.

## "The kind of person who hits his little sister"
game: f
kind: leftover

The character log's file still holds two early notes in Japanese. They are not in Chester's or Dularn's own entry but behind two objects, an organ pipe and a statue, where the English text did not write over them.

The one behind the pipe is about Chester: "Chester Stoddart. White knight burning for revenge. His feelings are so strong that he joins McGuire's men. The kind of person who hits his little sister." The word for revenge is misspelt: it says he burns for "review", as in homework. The other can only mean Dularn: "Mysterious sorcerer who comes and goes like a ghost. Acts in the shadows on someone's orders. Seems to be watching Adol."

proof: `CASTINFO.DAT` (`data_us`) records 142 (`CAST_C760`, "Organ Pipe") and 136 (`CAST_C700`, "Darkness Statue"), offset 0x78 on, the first character overwritten in both. That the game never shows them we take from their place: neither object is a page of the log.

## The sound crew's own list, Galick Gun included
game: both
kind: leftover

Both games carry the list of their sound effects as a plain text file, with the crew's remarks. Every line has a mark for its state: done, temporary, scrapped or not yet made. In the finished games every single one, 304 in Ys VI and 484 in Felghana, is marked "temporary".

Felghana's bosses are described with a fan's heart. Galbalan's great beam is his "Galick Gun", Vegeta's attack in Dragon Ball, and it lands with "ka-BOOOOOM". Garland turns into a "Wave Rider", as a Gundam does, and swallows Adol with "Another Dimension", which sounds like Saint Seiya. Lines with a cross name sounds that were given up. Two of Garland's are "false death" and "absorbs, comes back to life".

proof: `WAVE\EFFECT\EFFECTDEF.TXT` in both archives; Felghana's ids 171, 178, 181, 182, 192, 201, 202; the legend is in its second and third line. The game reads the file for names and numbers only; the remarks stand behind a semicolon.

## Cheat keys that a double clear unlocks
game: f
kind: hidden
pic: f-cheat.jpg

Finish The Oath in Felghana on Hard and on Nightmare, and four keys come alive in the story: F2 raises Adol by one level, F3 gives 10,000 gold, F4 gives 1,000 Raval ore, F5 heals Adol, one point after the other until he is full. They do nothing in the time attack.

In our run each key was pressed once: level 26 became 27, gold 4,249 became 14,249, ore 1 became 1,001, and 30 HP grew by one a frame, sixty a second, to 215. With only Hard cleared the same keys changed nothing. Guides know the keys from the Japanese release and leave open whether the Steam release still has them. It has.

They cost something. After the first use the game marks the session, and a marked clear sets no record and no leaderboard time.

To see it: the two clears are the lines `GameClearFlag=3` and `GameClearFlagNightMare=1` under `[game]` in `ysf_win.ini`.

proof: key handler `0x408c70` (F2 to F5: 0x5bdc95 > 0, 0x5bdc94 = 3, no time attack), effects in `src/ysf/plstate.c`, mark 0x5c5724. Runs: leg-22's save with the two ini lines, F2 F3 F4 F5 from frame 850, menu at 1190; control with `GameClearFlagNightMare=0`: unchanged. F5 = command 12 of `0x4f21c0`. The play `cheat-keys` repeats all four keys, with the HP set to 30 in memory first.

## Six seconds to reach the beach
game: vi
kind: hidden
pic: vi-beach.jpg

Boss Rush has a secret ending, and it is easy to miss even if you win. Majunun is the last fight. Land at least 20 hits in it, and when he falls one corner of the room quietly becomes a way out. You have about six seconds to walk into it. Nothing on the screen tells you. Then Adol is on the Moon Beach by day, and Olha comes down to meet him in beach clothes: "You've fought well."

Which corner it is depends on where Adol stands at the last blow. On the right half of the room it is a left corner, on the left half a right one. Normally it is one of the two far corners; the other pair is chosen if Adol is high in the air.

On Hard and on Nightmare she has a portrait of her own for the scene, a different one for each. On those two the game also writes a line called `SukuMizu`, Japanese for school swimsuit, into its settings file, with a number made from your Windows user name. Neither the game nor its configuration tools ever read it back. What it was for we do not know.

proof: `0x42e4f0` (stage byte 0x578c12 = 0, hits 0x579d10 >= 20, reset with the map; corner = x < 0, + 2 when height >= 4), `S_2009\WARP0` to `WARP3` (corners x 6.4, z 10.2 / -2.1), `TIMEATTACK.XSO` waits 360 frames, `S_0550\BIKINI.XSO`, `0x42e600` writes the key; the name is in no config exe. Runs: `bikini-hard`, `bikini-nightmare` (the end of a rush set in memory), picture at 4800. The full rush in `boss-rush` ended without the beach: Adol stayed away from the corner.

## Power Ring, Shield Ring, Clear Magic
game: f
kind: cut

After the three bracelets, the item list goes on with three more pieces of the same family. The Power Ring "raises attack while active", the Shield Ring raises defense, and both slowly use up magic. Clear Magic says: "When equipped, this will disable your magic." Rings of this kind were the magic of the original Ys III, so an early plan may have been to bring them back. That is our guess.

No chest, shop or person gives the Power Ring. Clear Magic is odder: every new game puts one in Adol's bag before the story starts, and never mentions it. The Shield Ring comes at the other end: the script that takes Adol off Genos Island near the end puts one in his bag without a word. You cannot see it. With all three in the bag the equipment screen showed none of them.

Their icons are still Ys VI's emelas crystals; [TCRF](https://tcrf.net/Ys:_The_Oath_in_Felghana_(Windows)) shows them.

proof: `INVINFO.DAT` 75 to 77 (icons `ma_03` to `ma_05`); all writes to those slots in all .XSO: the developers' menu (`S_1112`) and `S_6001\DETH_ISLAND.XSO` 0:528, started by `S_6001.XSO` 0:57. Run: 0x5c55bc, 0x5c55c0, 0x5c55c4 = 1, menu at 1240 to 1540. The exe: `0x413e70` (a new game) sets slots 0, 6, 12 and 77 = Clear Magic to 1; no instruction names slot 75 or 76 (`data_xrefs.tsv`), and what is left writes a slot by the number a shop, a pick-up or a script gives it (`0x4dac40`, `0x4e3810`, `0x4b63c0`).

## Yumina, Hugo and Cybele, who never got a part
game: vi
kind: cut

The cast list of Ys VI has people you never meet. Yumina, Hugo and Cybele have names in the English release and their animations are in the archive, but they stand on no map, not even in the developers' hall of characters. No line of dialogue mentions their names as speakers.

The animals were thinned out too: Fish 5, 6 and 7, a dragonfly and a butterfly are listed and drawn, and appear nowhere. One of the three homeless monsters below has a name as well: "Stoat EX".

proof: `CASTINFO.DAT` kinds 110, 116, 119, 150 to 152, 154, 155, 54; `reach.py`: nothing places, scripts or spawns them; `ANI\C_440`, `C_500`, `C_530`, `C_840` to `C_860`, `C_880`, `C_890`. Not put on screen: our attempt did not take.

## A settings line for speaking Osaka dialect
game: both
kind: hidden

Both games write a curious comment into their own settings file: "; use osaka.exe for dictionary". It belongs to `TextFilter_Dictionary`. Give that line the path of a text file with pairs of words, and the game swaps them in everything it says. The comment suggests what the programmers had in mind: the whole cast talking in Osaka dialect. We found no `osaka.exe` in either game.

In English it is nearly useless. The swap only looks at places where a double-width Japanese character begins, so plain English words are never touched.

proof: strings 0x52cc48 (Ys VI), 0x555a90 (Felghana); `0x4486f0` loads the list, `0x447270` / `0x42cab0` apply it at SJIS lead bytes. Run: `ini-dictionary` (Ys VI).

## "PikaLove"
game: f
kind: hidden

Beat the Black Pikkard, the hidden fight at the end of the time attack, and the game notes it in `ysf_win.ini` as `PikaLove=71519`. As long as the note is there, Time Attack stays open on the title screen even without a cleared game.

We tried it: with that line written by hand into the settings of a fresh game, Time Attack is on the title screen at once. Without it, it is not. The number is a kind of password, but a weak one: `PikaLove=1` opens the entry just as well. Only the game does not write a wrong number back when it saves its settings, so that one works once.

The victory does not count if you used the cheat keys.

proof: `0x4f21c0` sets 0x5c1f74 = 0x1175f unless 0x5c5724; `0x406180` reads, `0x407fd0` writes it if it is 71519; `0x414170`, the title's test, takes any value but 0. Runs: a fresh profile with `PikaLove` = 0, 1, 71519, title at 440. The fight itself and the writing back we only read.

## Too fast to be true
game: f
kind: hidden

The Oath in Felghana does not believe every clear time. If the game is finished sooner than a set limit, the clear is treated as cheated: no best time, no leaderboard. The limits are 75 minutes on Very Easy, 80 on Easy and Normal, 90 on Hard, 120 on Nightmare and Inferno.

We set the game's clock in memory and had it count the game as cleared, on Normal. At 79 minutes and 58 seconds it marked the session as cheated and kept no time. At 80 minutes it noted a best time of 80:00.

proof: the table in `0x4f21c0` (4,500,000 to 7,200,000 ms), port `src/ysf/xx4.c`. Runs: `cheat-keys` cut at 1243; at 1250 the clock 0x5c5728 = 287,900 or 288,000 frames, the mark 0x5c5724 = 0, and F5's object turned into the clear command (12 to 6). After it: mark 1, best time 0; mark 0, best time 4,800,016 ms. We did not play the ending itself.

## The Frog Game, and other names nobody was meant to read
game: vi
kind: leftover
pic: vi-frog.jpg

Every map has a working title in the list of scenes, and the English release translated those too. The hold of the Romun flagship, where Adol meets the admiral's beloved Elizabeth, is "Frog Game". Majunun's hall is the "Ruins Manju Room"; a manju is a steamed bun. There is an "Animal Land", a "Super Long Hallway" and a "Ruins Odd Room".

The Frog Game's folder also holds copies of the scripts from the admiral's cabin next door, left in Japanese. In them the admiral promises Elizabeth ten lively pikkards. In English it became "fourteen or so".

proof: `SCENELIST.SL` 136, 66, 224; `S_4611\STARTRELEASE.XSO` string 15 against `S_4610\STARTRELEASE.XSO` string 15. "Animal Land" (224, `s_9050`) is named only by the list. Run: map index 136, frame 1200.

## Two spare recordings of one song
game: vi
kind: leftover

The music folder holds the second track three times: `ys6_02.ogg`, `ys6_02_old.ogg` and `_ys6_02.ogg`. Only the first is on the game's play list. The other two differ from it by a fraction of a second. They are ordinary sound files; you can compare them in any player. We could not listen to them.

proof: `release\music`, `bgmdef.txt` id 31 = `Ys6_02`; lengths 99.67, 99.85 and 99.86 s; no other line of the list names them.

## The programmer's signature
game: both
kind: leftover

Both PC releases carry a line that is never shown: "Ys VI: The Ark of Napishtim - Universal English DX9 - Compiled on Apr 13 2018 at 06:33:24 by Sara Leen", and "Ys: The Oath in Felghana - Universal Bilingual DX9 Voice Edition - Compiled on Feb 19 2020 at 08:52:30 by Sara Leen". So the voices were being built in more than a year before the update that brought them, which TCRF dates to 2021.

proof: strings 0x5577b0 (Ys VI), 0x58e390 (Felghana); no reference to either in `data_xrefs.tsv`.

## Reserved: "this is the test message's third line"
game: f
kind: leftover

Four places in Felghana's item list are called "Reserved". Behind the first one's short English text the old Japanese description is still there, cut in half: "This is the second line of the test message. This is the third line of the test message."

The list also has each of the four statues twice. The second set reads "Its power has been completely drained", and no script ever hands one out.

proof: `INVINFO.DAT` 68 to 71 and 56 to 59; no .XSO reads or writes slots 56 to 59, and no instruction of the exe names one of them (`data_xrefs.tsv`).

## The room with the pin-ups
game: both
kind: hidden
pic: vi-room.jpg, f-room.jpg

"Hidden 0" is a small stage floating in a blue sky. Its walls are papered with a blue-haired girl, its floor with writing. In Ys VI sacks, a chest, rocks and pieces of ruin stand around it, and a monster attacks at once. Felghana took the room over, with a monster of its own.

It was a place to try things: the people in it have scripts that shake the screen and start effects no other script of the game uses. The one line of talk left in it, about what the Eresians did on Canaan Island, is the same in Felghana, a game with neither.

[TCRF](https://tcrf.net/Ys_VI:_The_Ark_of_Napishtim_(Windows)/Unused_Maps) knows the room and recognises the girl: Sakura, of the Japanese desktop-mascot program Ukagaka. That fits the next entry.

proof: `s_hidden0` is named only by the scene list, in both games. `S_HIDDEN0\TALKC220.XSO`, `TALKC290.XSO`: funcids 64, 135, 177, called nowhere else in Ys VI (`reach.py`). `TALKX000.XSO` is the line. Runs: Ys VI map index 227, Felghana map index 8 (save offset 0x120), frame 1100.

## The game can talk to a desktop mascot
game: both
kind: hidden

Japanese PCs of the time often had a little figure living on the desktop, a "ghost", that could speak lines other programs sent it. Both games can do that: with one setting on, they look for such a mascot and send it messages in its own language, SSTP. The wallpaper of the hidden room shows the best known of these figures.

To try it you need a mascot program that runs on your Windows, and `SSTPEnable` in the game's ini file. Our test runs answered in the mascot's place and got the game's messages; we did not try it with a real mascot.

proof: strings `SSTPEnable`, `SEND SSTP/1.1` (Ys VI file offsets 0x12b34c, 0x1341cc); `engine-quirks.md` 88; `ysf-boot.md` (the mutex `sakura`); scenarios `quit-title-sstp`, `error-bgmdef-sstp`.

## Twenty-three outtakes in the voice folder
game: f
kind: hidden

The folder `release\vo` holds the voices. Beside 1,936 files with numbers there are 23 with names: `Outake_1_Chester.ogg`, `Outake_1_Dogi.ogg` to `Outake_6_Dogi.ogg`, Elena, the Narrator, Mayor Edgar, and with the other spelling `Outtake_1_Galbalan.ogg`, Gardner, Hugo, McGuire and Nikolas.

The game never names them, so you cannot hear them by playing. No tool is needed: they are ordinary sound files, open them in any player. We know them by their names; what is said in them we have not written down.

proof: list of `release\vo`; "utake" is neither in the exe nor in any .XSO; the exe builds voice paths from a script's `<voice:N>` tag or its own `vo_NNNNN` strings (`release\vo\%s%s`).

## Voice lines nobody plays
game: f
kind: unused

179 of the numbered voice files are asked for by nothing we could find. The whole first block, from 01001 to 01059, is among them, and 41 files of the second; the rest are scattered.

Twenty-four of them are Garland's, 06104 to 06127, most of what he should shout in battle. [TCRF](https://tcrf.net/Ys:_The_Oath_in_Felghana_(Windows)/Unused_Voicelines) describes 22 of them: "You can run but you can't hide!", "Taste my pain, partake of my suffering!" The PSP version plays them. Every line on that page is in our count; the other 157 are not on it.

proof: 1,934 numbers `vo_NNNNN` in `release\vo`, less 1,626 numbers in `<voice:N>` tags of all .XSO, less the exe's 133 names. A number the exe calculates would escape this count.

## A cast on parade: the test hall for people
game: both
kind: leftover
pic: vi-npcs.jpg, f-npcs.jpg

In both games map 9000 is a hall where the characters stand in rows. Speak to one and he shows his portraits one after the other. In Ys VI the signs at the edge lead on to more people, then to the monsters, zone by zone, to the props, and to fights with Ernst and Geis.

In Felghana the labels were never translated and read like an artist's notes: "Elena, crying", "Dularn, beaten face", and for Chester "happy at having stabbed Dogi".

The maps are described by TCRF ([Ys VI](https://tcrf.net/Ys_VI:_The_Ark_of_Napishtim_(Windows)/Unused_Maps), [Felghana](https://tcrf.net/Ys:_The_Oath_in_Felghana_(Windows)/Unused_Maps)).

proof: Ys VI: `s_9000` to `s_9012` are named only by each other's exits and the scene list. Felghana: the same ring, and the exit lists of `S_5012` and `S_5112` name 9001 and 9009; how those two maps are reached we did not follow. `S_9000\TALKCHESTER.XSO` string 7, `TALKERENA.XSO` 3, `TALKDURAN.XSO` 1. Runs: Ys VI 208, Felghana 231.

## The monster zoos kill visitors in seconds
game: both
kind: leftover
pic: vi-limewater.jpg, vi-gravel.jpg, f-island.jpg

One test map per region, with one of each of its monsters, all awake. The list calls them "Enemy Limewater", "Enemy Alma's Grave" or "Enemy Test Island". Our Adol, loaded in from a normal save and left standing, was dead within some 250 frames in Ys VI's Limewater room and in two of Felghana's.

proof: `S_9003` to `S_9010` (Ys VI), `S_9002` to `S_9009` (Felghana), their `.SCT`. Runs: Ys VI 215, 217, Felghana 240; load confirmed at frame 832 (Ys VI), pictures at 1100.

## The prop room and its warning signs
game: vi
kind: leftover
pic: vi-objects.jpg

"Object Test" holds doors, boxes, switches and a cage on a chain. Among them are two things made for this room alone: a warning sign on a stand, and a black and yellow striped block with writing on its sides.

Both are known from [TCRF](https://tcrf.net/Ys_VI:_The_Ark_of_Napishtim_(Windows)).

proof: map index 218, `s_9011`; `MAPOBJ\CAUTION`, `MAPOBJ\CAUTION_01`. Run: frame 1100.

## A drawing instead of a floor
game: vi
kind: leftover
pic: vi-drawing.jpg

The maps "Test 0" to "Test 4" hold next to nothing. The three we loaded show a single block in the dark, and somebody covered it with a cartoon: a girl in a pink cap, with a speech bubble.

In Felghana two of these numbers became real places: "Berhardt Battle" and "Black Pikkard Battle", the two secret fights of the time attack, live in the folders `s_test0` and `s_test1`.

proof: Ys VI `s_test0` to `s_test5` are named only by the scene list; runs 230, 232, 235. Felghana: `SCENELIST.SL` 12 and 13; `s_test0` is named by the exe, `s_test1` by `S_1005\END_EVENT.XSO`; run 13 shows the Pikkard's text.

## The footstep test, and what it is called
game: both
kind: leftover
pic: f-steps.jpg

A black void with square samples of every floor in the game, each with a sign: a room to hear Adol's steps on stone, wood, carpet and grass. In Ys VI it is map 9040. In Felghana it lies in the folder `s_70\s_7000`.

That number has a past: in Ys VI, `s_7000` is a real map near the end of the story.

proof: `SCENELIST.SL`: "Footstep Test" (Ys VI 223), "(Footstep Test)" (Felghana 230); named by nothing else. Ys VI's `s_7000` is named by `S_1016\TALKTOONESELF.XSO`. Runs: Felghana 230.

## Olha's thanks for the mirror, still in Japanese
game: vi
kind: leftover

Olha has a scene for the moment Adol hands her all the fragments of her mother's mirror: she weeps, speaks of the priestesses before her and gives him a Seed of Defense. It has different words for one, two or three fragments. In the English release this script is still in Japanese from end to end.

The developers' menu confirms how it was meant: "No Mirror Fragments given to Olha", "One fragment given to Olha", and so on. The script hangs on a condition of the story, and we could not settle whether some order of play still leads to it. That it was left untranslated speaks against it.

proof: `MAP\S_02\S_0202\TALKORUHA3.XSO`, 32 Japanese strings; attached by `S_0202.XSO` 0:64 behind 0:40 (flag 152 = 2). `S_0551\ENCOUNTGASSHU3.XSO`. Flag 152 is a scratch flag that many scripts set; not followed further.

## "This is a bug. Please report the map"
game: f
kind: leftover

If you speak to Elena in one house at a point of the story when she should not be there, a script has an answer ready: a Japanese line that says, roughly, "This is a bug. Please report the map and the character's name. Flag: 3, start of the second quarry event." It was a note to the testers. Some thirty more stand in other people's scripts, and those were translated: "Bug. Report map/chara name. Flag: 9 - Epilogue."

You will not hear Elena's by playing normally: the line waits for a story flag, and once that flag is set the house no longer puts her in the room. For the others we did not trace the conditions.

proof: `MAP\S_01\S_0140\TALKELENA3.XSO` string 0, shown at 0:13 when flag 198 is 1 (test at 0:8); `S_0140.XSO` 0:91 skips the lines that place Elena when it is. `S_0130\TALKAIDA.XSO` 0:485 on.

## Farewells in Redmont that stayed Japanese
game: f
kind: leftover

Several talks were left in Japanese among English files. Alice would rather stay in town because Margo's cooking is better than the castle's. A boy is glad that the castle is gone, because now he can always be with his father. A man in another house wants to buy all the Raval ore in town.

No script of their maps mentions these files, so they cannot be started. Whether the same lines exist in English elsewhere we did not check.

proof: `S_0120\TALKALICE.XSO`, `TALKCLIS.XSO`, `TALKELENA.XSO`, `S_0130\TALKBOB.XSO`, `TALKSISTER.XSO`, `S_0170\TALKANTON.XSO`: their names are in no string of another script of the same map.

## Three monsters without a home
game: vi
kind: cut

The table of creatures has three monsters that appear on no map, not even in the test rooms: numbers 130, 410 and 500. Their animations are in the archive and their behaviour is still in the program, but their entries hold the table's blank values, 25 HP for example. We have not put them on screen.

proof: `CASTINFO.DAT` kinds 17, 45, 54 (states 6, 34, 43); no .SCT, no funcid 110 call, no spawner makes them (`reach.py`, `unreached.md`); `ANI\M_130`, `M_410`, `M_500` `.AIA` / `.ASO`.

## The shop wanted to sell by the dozen
game: vi
kind: cut

The shop's little box has two faces. You know the one that asks Yes or No. The other shows a number, "(1-N)", and multiplies the price. It is complete, but no line of the program ever asks for it, so potions are still bought one by one.

proof: `engine-quirks.md` 68: mode 5 of the box at `0x420520` is never written.

## Napishtim's places in Felghana's files
game: f
kind: leftover

Felghana was built on Ys VI, and it shows. Ten title pictures of places in Ys VI are still in its archive. TCRF has [pictures of them](https://tcrf.net/Ys:_The_Oath_in_Felghana_(Windows)), with many item icons of the older game and early models of five bosses.

Those models are still called `CHECK_BOSS`. The program names none of them.

proof: `unused.py`: `IMAGE\MAP_NAME12` to `MAP_NAME21`, `MAPOBJ\CHECK_BOSS2` to `CHECK_BOSS5` not named in the exe or any archive file; in Ys VI's exe the same ten picture names are listed (file offset 0x133bd8 on).
