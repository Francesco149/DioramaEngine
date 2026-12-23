# Hidden, cut and unused content

Ys VI: The Ark of Napishtim and Ys: The Oath in Felghana, the Steam releases. The pictures are the original program's, running (`tools/farm/farm.py scen --real`), with a value in
memory or in a copy of a save changed as the entry says. "Named nowhere" = searched in the exe and in every script, table, exit list and model of the archives
(`tools/formats/reach.py` for Ys VI's map graph, `tools/formats/unused.py`, a search for the map names in both games; names a program could build from numbers are said where they matter).
Fans' earlier finds are linked where we found them, mostly The Cutting Room Floor (TCRF); our search for them was short.

## The developers' event menu is still in Ys VI, translated
game: vi
kind: hidden
pic: vi-dev-menu.jpg

The first map of a new game, the beach at night, starts by looking at one switch. If it is on, the story does not begin: a menu opens, "Select a choice", with "Start from the beginning", Main 1 to 6, Quatera Sub, Rimorge Sub, Tres Mares Sub, Enemy Balance and Boss Balance. Behind them lie further menus with story scenes by name: "*Isha flees 1", "*Ord at the broken bridge", "*Receiving blue emelas sword".

Nothing in the game turns that switch on. We turned it on in memory while a new game was starting, and the menu came up at once. It was translated into English with the rest, although no player should ever see it. We opened the main list; we have not tried every row behind it.

To see it: hold the 32-bit value at `0x579c24` at 1 while you start a new game. TCRF's pages on the game do not mention the menu.

proof: `MAP\S_05\S_0551\S_0551.XSO` 0:12 tests flag 87 (flags at 0x579ac8, so 0x579c24); rows = its funcid 85 calls. No script sets flag 87 (funcid 155 over all .XSO) and no instruction refers to 0x579c24 (`data_xrefs.tsv`). Run: `newgame-intro` cut at 560, poke `579c24=1` from 549, picture at 1100.

## Felghana has one too, with a boss test and "Event Skip"
game: f
kind: hidden
pic: f-dev-menu.jpg

The same trick is in The Oath in Felghana, on the island road by night where the game begins. "Please make your selection:" offers the Prologue, the six main parts by name (Tigray Quarry, Illburns Ruins, Abandoned Mine ..), the Epilogue, General Messaging, Escort Event, Boss Test, "*Event Skip" and "*Return to title screen".

The pages behind it list the story scene by scene. Boss Test has fifteen rows, from "* Dularn 1" to "* Galbalan", and its scripts set Adol's level to suit. Escort Event offers both escort missions, General Messaging the townspeople's talk at fourteen points of the story.

To see it: hold the 32-bit value at `0x5c5640` at 1 while a new game starts. In our run the top line of the menu worked as shown; we read the sub-menus in the scripts and did not walk through them.

proof: `MAP\S_11\S_1112\S_1112.XSO` 0:19 tests flag 108 (flags at 0x5c5490, so 0x5c5640); no .XSO sets it, no instruction refers to the address. Sub-menus `MAIN1`, `BOSSBALLANCE`, `GENERALMESS`, `GUARD_EVENT`. Levels: funcids 240 / 241, called by 32 scripts, among them `S_1112`'s boss rows (`ysf-script-funcs.md`). Run: `newgame-boot` cut at 650, poke `5c5640=1` from 481, picture at 1190.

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
pic: vi-kiiro-map.jpg

Map 225 has "???" for a name. It is a foggy green gorge with four monsters, one of them with 7,610 HP, and two moving platforms. At its far end stands a girl who is nowhere else in the game. She plays the frightened victim ("What are you doing in my house?"), then drops the act: "What kind of a man does nothing when there's a super sexy girl acting all bashful and flustered in front of him?"

As a reward she will answer one of three questions: "1) Why is Olha the strongest character? 2) Why is Geis actually the protagonist? 3) Why is Ur actually a pretty girl?" Adol, as ever, says nothing, and she sends him home: "I'm starting to feel really stupid." Her 41 lines were all translated.

Her figure and her name are known from [TCRF](https://tcrf.net/Ys_VI:_The_Ark_of_Napishtim_(Windows)). Our picture shows the gorge; we did not get as far as her in our run and read her lines in the script.

proof: `S_9100.XSO` places kind 162 at z = 84; `TALKKIIRO.XSO`, strings 0 to 40; `S_9100.SCT`: M280, M450, M100, M530. `s_9100` is named only by the scene list, kind 162 by no other script or cast file. Run: map index 225, frame 1455.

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

[TCRF](https://tcrf.net/Ys:_The_Oath_in_Felghana_(Windows)/Unused_Voicelines) has a page on unused lines. We did not compare our count with it.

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
