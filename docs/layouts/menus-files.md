# Menus, game flow, files, system: layouts and tables

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

Addresses are RVAs. "Live" = read in the running game; everything else was read in the code.

## 1. Menus

Handle = file number << 20 | menu number << 12 | element number (each from 1). Resolve: element 0x204ce0, menu 0x1f9940, by name 0x206a30.

| Address | Type | Meaning | Live |
|---|---|---|---|
| 0x579f20 | int 2 | menu picture ratio, width and height | yes, 16 and 9 |
| 0x579f28 | float | ratio | yes |
| 0x579f2c | text | folder of ui.ui | yes, `ui\` |
| 0x57a030 | int | number of languages | yes |
| 0x57a034 | text 100 x 20 | language names | yes |
| 0x57a804 | int | current language | yes |
| 0x57a808 | int | places in the text table | yes, 800 (697 used) |
| 0x57a810 | pointer | text table, 0x838 each: used +0, key +4, text +0x36 (up to 0x800) | yes |
| 0x57a818 | int | current pointer picture | |
| 0x57a81c | int | pointer hidden | yes |
| 0x57a820 | 0x90 each | pointer pictures: size +0, sprite +8, name +0xc, shadow +0x4c, +0x50 | |
| 0x57acf0 | 50 pointers | layout files, 0x298 each: name +0, 50 menu pointers +0x108 | yes, 15 files |
| 0x57ae80 / 0x57ae84 | float | volume_attenuation / menu volume | |
| 0x57ae88 | int | menus on screen (at most 20) | yes |
| 0x57ae8c | 5 ints each | id, visible, modal (menus below inactive), covers (menus below hidden), layer | yes |
| 0x57b020 / 0x57b030 | pointer | element under the mouse / active element | |
| 0x57b038 | int | menu clock, ms | |
| 0x57b03c, 44 | int | back and enter key of this frame. 0x57b040 and 0x57b048 belong to them; which key is which was not made out | |
| 0x57b050 | function | input function given to message 248 | |
| 0x57b058 / 5c | float | mouse place in menu units | yes, -1 when hidden |
| 0x57b060, 64, 68, 6c, 70 | int | mouse buttons and wheel | |
| 0x57b078, 0x57b09c-ec | | tooltip element, font, size, colours | |
| 0x57b0f0-0x57b24c | | help balloon element, font, colours, arrows | |
| 0x57b25c / 0x57b260 | int | menu units, width and height | yes, 1600 and 900 |
| 0xe54040 | 50 x 16 | menus the game opened: id +0, function +8 | |

Menu, 0x3c8 bytes: file +0, name +8, 100 element pointers +0x40, event queue +0x360 (5 x 16 bytes from +0x368), callback +0x3b8, inactive +0x3c0, open +0x3c4.
Element, 0x98 bytes: menu id +0, name +4, type +0x38, hidden +0x3c, disabled +0x40, held +0x44, tooltip key +0x48, guide key +0x68, data pointer +0x88, own drawing +0x90 (names, types and flags live).

rect = four floats: left, right, top, bottom, as parts of the screen (0 to 1). Colours are 0xAABBGGRR. Both checked in the running game on 1,690 elements.

| Type | Kind | Data bytes | Fields |
|---|---|---|---|
| 1 | button | 0x27c | rect +0xe4, text +0x1d8, textid +0x23c, colours +0x270 |
| 2 | tab | 0x230 | group +0, rect +0x98, textid +0x134 |
| 3 | spin | 0x3e4 | rect +0, text +0x380, colour +0x320 |
| 4 | slider | 0x418 | steps +0x20, limits +0x24 +0x28, position +0x2c, fraction +0x34, readonly +0x414 |
| 5 | checkbox | 0x234 | on +0xa0, rect +0xa4 |
| 6 | radio | 0x23c | on +0xa0, rect +0xa4, group +0x13c |
| 7 | editbox | 0x6a0 | rect +0, password +0x20, readonly +0x34, multiline +0x38 |
| 8 | list | 0x790 | selectable +4, rows +8, first +0xc, has selection +0x10, selected +0x14, columns +0x20, widths +0x24 x20, column types +0x74 x20, row height +0xcc, rect +0xd0, cells +0xf0, row offsets +0x100, order +0x108, colours +0x118 |
| 9 | pull-down | 0xc40 | rect +8, count +0x4c8, selected+1 +0x4d0, texts +0x4e0 |
| 10 | text | 0x10c | rect +0, text +0x6c, colour +0x104, behind it +0x108 |
| 11 | bitmap | 0x54 | sprite +4, rect +0x44 |
| 12 | darkbox | 0x14 | rect +0, colour +0x10 |

### Events, function(menu id, event, value, element name)

| Event | When | Value |
|---|---|---|
| 1 / 2 | made / removed | 0 |
| 3 / 4 | shown / hidden | 1 = uncovered / covered by another menu |
| 5 | every frame before drawing | menu is inactive |
| 6, 7, 8 | back, previous, next key | 0 |
| 9 | button clicked | 0 |
| 0xa | tab chosen / left | 0 / 1 |
| 0xb | spin button | 0 down, 1 up |
| 0xc | slider moved | 1 dragged, 2 let go, 0 by its buttons or by a message; the position is in the element (+0x2c) or from message 304 |
| 0xd | checkbox | on |
| 0xe | radio button | 0 |
| 0xf | list row | 0 click, 1 double click within 300 ms |
| 0x10 | list header | column |
| 0x11 | edit box finished | 1-4 (which is which not checked) |
| 0x12 | pull-down choice | index |
| 0x13 | draw this element yourself | |
| 0x14 | help balloon pressed | |

Events 9 to 0x14 go through the queue function 0x1f9980(menu, event, value, element) and the function in message 248's callback 0x120450, which stores them for message 246 (0xe4b364 menu, 0xe4b348, 0xe4b340, 0xe4b350).

Draw order in 0x200540: event 5 for all shown menus, lists, elements in file order (0x1ffb80, 0x1ffa00), open pull-down, help balloon, tooltip 0x1ffdc0, pointer 0x2003f0. Input: 0x200190(dt).

### Layout file grammar (`ui.ui`, `*.mnu`, `*.str`)

`ui.ui` (0x2049b0): `ratio w:h`, `uidef { addmenu file.mnu ... }`, `pointer { normal { sprite, shadow, sizex, sizey } }`, `tooltip { }`, `guide { }`, `volume_attenuation`.
`.mnu` (0x2039f0): blocks `dialog { name, item_button { }, item_tab { }, ... }`; at most 50 dialogs per file and 100 elements per dialog.
`.str` (0x204390): one text per line, `KEY text`; `/r` = new line. Every `.str` in the ui folder is a language (at most 20).
Words of each block, with the reader kind and the place in the data block (S = data block of the element, E = the element, P = the part):

```
## 0x200e20 type=None size=None
   pos: float P + 0x48
   font: word P
   fontsize: float P + 0x44
   align: word local_88
   left: (word or special)
   center: (word or special)
   right: (word or special)
## 0x200fe0 type=None size=None
   rect: rect P + 0xe4
   sprite1: word P + 0x24
   sprite2: word P + 100
   sprite3: word P + 0xa4
   sample1: word P + 0xfc
   sample2: word P + 0x13c
## 0x201180 type=1 size=0x27c
   name: word E + 4
   tooltip: word E + 0x48
   guide: word E + 0x68
   button: 0x200fe0 S
   text: text{} S + 0x17c
   textid: word S + 0x23c
   color1: colour S + 0x270
   color2: colour S + 0x274
   color3: colour S + 0x278
## 0x2013c0 type=None size=None
   buttonssize: float P + 0x10
   type: int P + 0x14
   button1: 0x200fe0 P + 0x18
   button2: 0x200fe0 P + 0x194
## 0x2014d0 type=3 size=0x3e4
   name: word E + 4
   tooltip: word E + 0x48
   rect: rect S
   spin: 0x2013c0 S + 0x10
   text: text{} S + 0x324
   color: colour S + 800
## 0x2016a0 type=None size=None
   rect: rect P + 4
   size: float P + 0x30
   sprite1: word P + 0x3c
   sprite2: word P + 0x80
   buttonssize: float P + 0x118
   button0: 0x200fe0 P + 0x11c
   button1: 0x200fe0 P + 0x298
   sample: word P + 0xd4
## 0x2018b0 type=4 size=0x418
   name: word E + 4
   tooltip: word E + 0x48
   slider: 0x2016a0 S
   readonly: int S + 0x414
## 0x201a30 type=2 size=0x230
   name: word E + 4
   tooltip: word E + 0x48
   guide: word E + 0x68
   group: int S
   rect: rect S + 0x98
   sprite1: word S + 0x14
   sprite2: word S + 0x54
   textid: word S + 0x134
   text: text{} S + 0x170
   color1: colour S + 0x168
   color2: colour S + 0x16c
   sample1: word S + 0xb0
   sample2: word S + 0xf0
## 0x201d00 type=5 size=0x234
   name: word E + 4
   tooltip: word E + 0x48
   guide: word E + 0x68
   rect: rect S + 0xa4
   spriteposx: float S + 8
   spriteposy: float S + 0xc
   spritesizex: float S + 0x10
   spritesizey: float S + 0x14
   sprite1: word S + 0x20
   sprite2: word S + 0x60
   textid: word S + 0x13c
   text: text{} S + 0x174
   color: colour S + 0x170
   sample1: word S + 0xbc
   sample2: word S + 0xfc
## 0x202000 type=6 size=0x23c
   name: word E + 4
   tooltip: word E + 0x48
   group: int S + 0x13c
   rect: rect S + 0xa4
   spriteposx: float S + 8
   spriteposy: float S + 0xc
   spritesizex: float S + 0x10
   spritesizey: float S + 0x14
   sprite1: word S + 0x20
   sprite2: word S + 0x60
   textid: word S + 0x144
   text: text{} S + 0x17c
   color: colour S + 0x178
   sample1: word S + 0xbc
   sample2: word S + 0xfc
## 0x202300 type=0xb size=0x54
   name: word E + 4
   tooltip: word E + 0x48
   guide: word E + 0x68
   rect: rect S + 0x44
   sprite: word S + 4
## 0x2024a0 type=0xc size=0x14
   name: word E + 4
   tooltip: word E + 0x48
   rect: rect puVar3
   color: colour puVar3 + 4
## 0x202620 type=None size=None
   password: int P + 0x10
   text: text{} P + 0x1a0
   color1: colour P + 0x260
   color2: colour P + 0x264
   backcolor: colour P + 0x268
   readonly: int P + 0x24
   multiline: int P + 0x28
   spacing: float P + 0x2c
## 0x202800 type=7 size=0x6a0
   name: word E + 4
   tooltip: word E + 0x48
   rect: rect S
   editbox: 0x202620 S + 0x10
   slider: 0x2016a0 S + 0x288
   sliderwidth: float S + 0x284
## 0x2029e0 type=None size=0x280
   rect: rect P + 0xd0
   spacing: float P + 0xcc
   numcolumns: int P + 0x20
   selectable: int P + 4
   text: text{} P + 300
   color1: colour P + 0x118
   color2: colour P + 0x11c
   color3: colour P + 0x120
   backcolor: colour P + 0x124
   autosizeback: int P + 0x128
   sortbar: int P + 0x1ec
   sortbarheight: float P + 0x1f8
   sortbartext: text{} P + 0x1fc
   sortbartextcolor: colour P + 700
   sortbartextcolor2: colour P + 0x2c0
   sortbartextcolor3: colour P + 0x2c4
   sortbackcolor: colour P + 0x2c8
   sort: int P + 0x2cc
   sortsprite1: word P + 0x2d8
   sortsprite2: word P + 0x318
## 0x202e70 type=8 size=0x790
   name: word E + 4
   tooltip: word E + 0x48
   list: 0x2029e0 S
   slider: 0x2016a0 S + 0x378
   sliderwidth: float S + 0x374
## 0x203020 type=9 size=0xc40
   name: word E + 4
   tooltip: word E + 0x48
   rect: rect S + 8
   noselection: int S + 0x18
   search: int S + 0x20
   pullwidth: float S + 0x1c
   text: text{} S + 0x308
   editbox: 0x202620 S + 0x98
   textcolor: colour S + 0x3c8
   backcolor: colour S + 0x3cc
   spacing: float S + 0x3d4
   visiblerows: int S + 0x3d0
   pullbackcolor: colour S + 0x3d8
   pulltextcolor1: colour S + 0x3dc
   pulltextcolor2: colour S + 0x3e0
   switchsize: float S + 0x3e4
   sprite1: word S + 0x400
   sprite2: word S + 0x440
   sample: word S + 0x484
   slider: 0x2016a0 S + 0x518
   sliderwidth: float S + 0x514
   spin: 0x2013c0 S + 0x930
## 0x203440 type=10 size=0x10c
   name: word E + 4
   tooltip: word E + 0x48
   rect: rect S
   text: text{} S + 0x10
   textid: word S + 0xd0
   color: colour S + 0x104
   backcolor: colour S + 0x108
## 0x2036d0 type=None size=None
   name: word local_88
   item_button: 0x203640 
   item_tab: 0x203640 
   item_spin: 0x203640 
   item_slider: 0x203640 
   item_checkbox: 0x203640 
   item_radio: 0x203640 
   item_editbox: 0x203640 
   item_list: 0x203640 
   item_pull: 0x203640 
   item_text: 0x203640 
   item_bitmap: 0x203640 
   item_darkbox: 0x203640 
## 0x203b60 type=None size=0x298
   addmenu: word 
## 0x203cc0 type=None size=None
   sprite: word local_88
   shadow: word local_88
   sizex: (word or special)
   sizey: float lVar4
## 0x203e40 type=None size=None
   normal: (word or special)
## 0x203f00 type=None size=None
   font: word &DAT_14057b09c
   fontsize: float &DAT_14057b0e0
   fontcolor: colour &DAT_14057b0e4
   backcolor: colour &DAT_14057b0e8
   bordercolor: colour &DAT_14057b0ec
## 0x204060 type=None size=None
   font: word &DAT_14057b0f8
   fontsize: float &DAT_14057b13c
   fontcolor: colour &DAT_14057b140
   backcolor: colour &DAT_14057b144
   bordercolor: colour &DAT_14057b148
   arrow_tl: word &DAT_14057b14c
   arrow_tr: word &DAT_14057b18c
   arrow_bl: word &DAT_14057b1cc
   arrow_br: word &DAT_14057b20c
## 0x2049b0 type=None size=None
   ratio: (word or special)
   uidef: (word or special)
   pointer: (word or special)
   tooltip: (word or special)
   guide: (word or special)
   volume_attenuation: (word or special)
```

### Dialogs (live: 130 in 15 files, 1690 elements)

Full element list with types: `menus-files/live_dialogs.json`; what the code uses: `menus-files/dialogs.json`. Function = the game function that gets the events.

| File | Dialog | Id | Elements | Function | Elements it reacts to |
|---|---|---|---|---|---|
| main.mnu | main_menu | 0x101000 | 12 | 0xa9650 | BESTLAPS, BIKE, ERROR, EXIT, HOME, MULTIPLAYER, PROFILES, SETTINGS, TESTING, VIEWREPLAYS |
| main.mnu | exit_confirm | 0x102000 | 6 | 0xa9bd0 | NO, YES |
| main.mnu | IDD_SPLASH | 0x103000 | 1 | 0xd9240 |  |
| main.mnu | idd_home | 0x104000 | 1 | 0x8d4a0 |  |
| main.mnu | idd_viewer | 0x105000 | 6 | 0xeade0 | BACK, GUIDE |
| main.mnu | idd_background | 0x106000 | 1 | 0xd93c0 |  |
| main.mnu | idd_corruptedpaints | 0x107000 | 5 | 0xa9c60 | CLOSE |
| main.mnu | idd_error | 0x108000 | 5 | 0xaa0e0 | CLOSE |
| testsetup.mnu | idd_testing_setup | 0x201000 | 10 | 0x1198f0 | BACK, BIKECHOOSE, CATEGORY, CHANGETRACK, START |
| testsetup.mnu | idd_track_info | 0x202000 | 15 | 0x118840 | CLOSE |
| testsetup.mnu | idd_testing_set | 0x203000 | 16 | 0x119160 | CONDITIONS, CRASHMODE, DAMAGE, REALISTIC, TEMPERATURE, TERRAINDEFORMATION, TRACKCONDITIONS, WINDDIRECTION, WINDSPEED |
| testsetup.mnu | idd_track_image | 0x204000 | 3 | 0x118dc0 | TRACK_INFO |
| testsetup.mnu | idd_bikechoose | 0x205000 | 47 |  | not opened by a name in the code |
| testsetup.mnu | idd_bikechoose2 | 0x206000 | 43 |  | not opened by a name in the code |
| testsetup.mnu | idd_bikeinfo | 0x207000 | 17 | 0x94a10 | BACK |
| test.mnu | testing_pit | 0x301000 | 14 | 0xe2650 | BACK, EVENTINFO, GARAGE, LAPS, PHOTO, REPLAY, SETTINGS, START, TRACKINFO, TRAINER |
| test.mnu | test_panel | 0x302000 | 5 | 0xf1fc0 | CONTINUE, REPLAY, SETTINGS, TOPIT |
| test.mnu | idd_laps | 0x303000 | 5 | 0xe33a0 | EXPORT |
| test.mnu | idd_eventinfo | 0x304000 | 8 | 0xe2e30 | RESETTRACK |
| test.mnu | testing_hud | 0x305000 | 3 | 0xf31f0 |  |
| test.mnu | idd_testingexit | 0x306000 | 6 | 0xe3300 | NO, YES |
| test.mnu | idd_track_info_pit | 0x307000 | 6 |  | not opened by a name in the code |
| test.mnu | idd_trainer | 0x308000 | 10 | 0xe6470 | ADD, ENABLE, LEAD, REMOVE, SAVE |
| test.mnu | idd_trainer_save | 0x309000 | 8 | 0xe40b0 | CANCEL, LIST, OK, TRAINERNAME |
| test.mnu | idd_trainer_overwrite | 0x30a000 | 6 | 0xe4000 | NO, YES |
| test.mnu | idd_trainer_add | 0x30b000 | 7 | 0xe5540 | CANCEL, LIST, OK |
| test.mnu | idd_photo | 0x30c000 | 6 | 0x8dad0 | BACK, GUIDE |
| options.mnu | idd_options | 0x401000 | 11 | 0xd79d0 | BACK, DONE, GFX_TAB, INPUT2_TAB, INPUT3_TAB, INPUT_TAB, MISC_TAB, OTHERS_TAB |
| options.mnu | IDD_options_confirm | 0x402000 | 6 | 0xd7f40 | NO, YES |
| options.mnu | idd_graphic_options | 0x403000 | 41 | 0xd4580 | 3DGRASS, ANISO, ANTIALIAS, BIKESREFLECTION, BIKESSHADOW, BPP, DETAILBIAS, DRAWDIST, FREQUENCY, FULLSCREEN, RESOLUTION, SCREENRATIO, SHADERS, TERRAINDETAILBIAS, TEXTUREFILTER, TEXTURESIZE, TRACKSCREENS, VSYNC |
| options.mnu | idd_wait_control | 0x404000 | 5 | 0xcb4e0 | CANCEL |
| options.mnu | idd_calibration | 0x405000 | 51 | 0xca520 | CANCEL, JOYSTICK, OK |
| options.mnu | idd_input_options | 0x406000 | 57 | 0xcce50 | BRAKE, CALIBRATION, CLUTCH, COMBINEDBRAKES, COMBINEDBRAKES_MAX, COMBINEDBRAKES_MIN, CONTROLLERPROFILE, CONTROLS, CURCONTROL, DEADZONE, DIRECTLEAN, FBLEAN, FFENABLE, FFREVERSE, FFSTRENGTH, GAIN, LEAN, LINEARITY, LRLEAN, R |
| options.mnu | idd_input2_options | 0x407000 | 61 | 0xcff70 | ANGRYGESTURE, ANGRYGESTURE_STATE, CHANGEVIEW, CHANGEVIEW_STATE, CHAT, CHAT_STATE, COMPLAINT, COMPLAINT_STATE, DAB, DAB_STATE, HEADING, HEADING_STATE, LOOKBACK, LOOKBACK_STATE, LOWSPEED, LOWSPEED_STATE, PRELOAD, RAISEARM, |
| options.mnu | idd_misc_options | 0x408000 | 59 | 0xd14e0 | AEROVOLUME, BRAKESVOLUME, CONN_TYPE, DATE1, DATE2, DATE3, DRIVINGCHAT, FLAGS, HIDENAMES, MASTERVOLUME, MUSICVOLUME, PITENVIRONMENTSOUNDS, REMOTEBIKESVOLUME, SKIPINTRO, TRACKHELP, UIVOLUME, UNITSMETRIC, UNITSUK, UNITSUS |
| options.mnu | idd_switch | 0x409000 | 7 | 0xd7de0 | NO, YES |
| options.mnu | idd_others_options | 0x40a000 | 53 | 0xd2510 | AUTOCLUTCH, AUTORIDERDAB, AUTORIDERFBLEAN, AUTORIDERLRLEAN, AUTORIDERSIT, AUTOSHIFT, AUTOTYRESCHANGE, BRAKEHELP, CORNERANTICIPATION, CORNERANTICIPATIONSCALE, EXTVIEWDIST, EXTVIEWDYNAMIC, EXTVIEWFOLLOWBIKE, EXTVIEWHEIGHT, |
| options.mnu | idd_input3_options | 0x40b000 | 63 | 0xd0a20 | INSTANTREPLAY, INSTANTREPLAY_STATE, REPLAYFOVCLOSE, REPLAYFOVCLOSE_STATE, REPLAYFOVOPEN, REPLAYFOVOPEN_STATE, REPLAYMOVEBACKWARD, REPLAYMOVEBACKWARD_STATE, REPLAYMOVEDOWN, REPLAYMOVEDOWN_STATE, REPLAYMOVEFORWARD, REPLAYM |
| replay.mnu | idd_replay | 0x501000 | 33 | 0xbd690 | ADVANCE_FRAME, CHANGE_CAMERA, CHANGE_DRIVER, DONE, END, FAST_FORWARD, HELP, INFO, JUMPTOCONTACT, JUMPTORUN, JUMPTOSESSION, LIVE, PLAY_PAUSE, REPLAY_SLIDER, REWIND, REWIND_FRAME, REWIND_SLOW, SAVE, SETTINGS, SLOW_MOTION,  |
| replay.mnu | idd_replay_save | 0x502000 | 7 | 0xbce80 | CANCEL, LIST, OK, REPLAYNAME |
| replay.mnu | idd_dummy | 0x503000 | 0 | 0x8dd20 |  |
| replay.mnu | idd_replay_overwrite | 0x504000 | 6 | 0xbcdd0 | NO, YES |
| replay.mnu | idd_intro | 0x505000 | 1 | 0xc2b20 |  |
| replay.mnu | idd_replay_straightrhythm | 0x506000 | 32 | 0xbd690 | ADVANCE_FRAME, CHANGE_CAMERA, CHANGE_DRIVER, DONE, END, FAST_FORWARD, HELP, INFO, JUMPTOCONTACT, JUMPTORUN, JUMPTOSESSION, LIVE, PLAY_PAUSE, REPLAY_SLIDER, REWIND, REWIND_FRAME, REWIND_SLOW, SAVE, SETTINGS, SLOW_MOTION,  |
| replay.mnu | idd_replay_info | 0x507000 | 12 | 0xbf610 | BLACKFLAG, JUMPTOLAP |
| replay.mnu | idd_replay_telemetry | 0x508000 | 7 | 0xc2400 | BRAKE, REARBRAKE, THROTTLE |
| replay.mnu | idd_replay_classification | 0x509000 | 4 | 0xc0320 | LIST |
| replay.mnu | idd_replay_straightrhythm_info | 0x50a000 | 9 | 0xc19a0 |  |
| replay.mnu | idd_replay_name | 0x50b000 | 1 | 0xc28a0 |  |
| replay.mnu | idd_replay_holeshot | 0x50c000 | 2 |  | not opened by a name in the code |
| viewreplays.mnu | idd_viewreplays | 0x601000 | 8 | 0xeb790 | BACK, DELETE, REPLAYLIST, VIEW |
| viewreplays.mnu | idd_confirm_replay_delete | 0x602000 | 6 | 0xeb220 | NO, YES |
| connection.mnu | connection_dialog | 0x701000 | 7 | 0x950a0 | CANCEL |
| connection.mnu | idd_password | 0x702000 | 10 | 0xb2700 | CANCEL, OK |
| connection.mnu | idd_datamismatch | 0x703000 | 6 | 0x96210 | CLOSE |
| garage.mnu | idd_garage | 0x801000 | 47 | 0x9e020 | BIKECLEAN, COMPARESETUP, COPYFROM, CURSETUP, DELETE, DONE, DRIVETRAIN_TAB, DRYQUAL, DRYRACE, EXPORT, FRONTCURTYRESET, FRONTTYRESETRESET, GENERAL_TAB, INFO, NOTES, OTHERS_TAB, REARCURTYRESET, REARTYRESETRESET, SAVE, SAVEA |
| garage.mnu | idd_setup_copyfrom | 0x802000 | 8 | 0xa13e0 | CANCEL, OK, SETUPSLIST, TRACKSLIST |
| garage.mnu | idd_garage_general | 0x803000 | 33 | 0xa2110 | FRONTBRAKEDISC, FRONTBRAKELEVERAGE, FRONTBRAKEMASTERCYLINDER, FRONTCOMPOUND, FRONTPRESSURE, FRONTTYRESET, FUELFILLTO, REARBRAKEDISC, REARBRAKEMASTERCYLINDER, REARCOMPOUND, REARPRESSURE, REARTYRESET |
| garage.mnu | idd_garage_general2 | 0x804000 | 30 | 0xa2fb0 | FRONTBRAKEDISC, FRONTBRAKELEVERAGE, FRONTBRAKEMASTERCYLINDER, FRONTCOMPOUND, FRONTPRESSURE, FRONTTYRESET, REARBRAKEDISC, REARBRAKEMASTERCYLINDER, REARCOMPOUND, REARPRESSURE, REARTYRESET |
| garage.mnu | idd_garage_drivetrain | 0x805000 | 28 | 0xa5d50 | FRONTSPROCKET, GRAPH, REARSPROCKET |
| garage.mnu | idd_garage_drivetrain2 | 0x806000 | 9 | 0xa6050 | FRONTSPROCKET, REARSPROCKET |
| garage.mnu | idd_garage_suspensions | 0x807000 | 30 | 0xa3cf0 | FRONTCOMPRESSION, FRONTOIL, FRONTPRELOAD, FRONTREBOUND, FRONTSPRING, REARCOMPRESSION, REARPRELOAD, REARREBOUND, REARSPRING |
| garage.mnu | idd_garage_suspensions2 | 0x808000 | 33 | 0xa48b0 | FRONTCOMPRESSION, FRONTOIL, FRONTPRELOAD, FRONTREBOUND, FRONTSPRING, REARFASTCOMPRESSION, REARPRELOAD, REARREBOUND, REARSLOWCOMPRESSION, REARSPRING |
| garage.mnu | idd_garage_others | 0x809000 | 14 | 0xa6140 | FRONTRIDEHEIGHT, OFFSET, RODLENGTH, SWINGARMLENGTH |
| garage.mnu | idd_garage_others2 | 0x80a000 | 18 | 0xa62e0 | ENGINEMAPPING, FRONTRIDEHEIGHT, OFFSET, RODLENGTH, SWINGARMLENGTH |
| garage.mnu | idd_setup_save | 0x80b000 | 9 | 0xa0ab0 | CANCEL, COMMON, LIST, OK, SETUPNAME |
| garage.mnu | idd_setup_delete | 0x80c000 | 6 | 0xa1000 | NO, YES |
| garage.mnu | idd_setup_saveconfirm | 0x80d000 | 7 | 0xa03e0 | CANCEL, NO, YES |
| garage.mnu | idd_setup_defaultsaveconfirm | 0x80e000 | 7 | 0xa05f0 | CANCEL, NO, YES |
| garage.mnu | idd_setup_overwrite | 0x80f000 | 6 | 0xa0ee0 | NO, YES |
| garage.mnu | idd_setup_notes | 0x810000 | 7 | 0xa1630 | CANCEL, OK |
| garage.mnu | idd_setup_shared | 0x811000 | 7 | 0xa1f90 | CANCEL, LIST, SAVE |
| garage.mnu | idd_garage_test | 0x812000 | 11 | 0xa7150 | DONE, RIDERSAG, STATICSAG |
| profiles.mnu | idd_profiles | 0x901000 | 23 | 0xb3310 | CURPROFILE, DELETE, DONE, GUIDCOPY, LANGUAGE, MODIFY, NEW, NICKNAME |
| profiles.mnu | idd_profilemodify | 0x902000 | 11 | 0xb3810 | CANCEL, NAME, OK, RACENUM, SUITNAME |
| profiles.mnu | idd_profiledeleteconfirm | 0x903000 | 6 | 0xb3bd0 | NO, YES |
| profiles.mnu | idd_bestlaps | 0x904000 | 8 | 0x8e9c0 | BACK, CURBIKE, EXPORT |
| profiles.mnu | idd_bestoverall | 0x905000 | 1 |  | not opened by a name in the code |
| profiles.mnu | idd_bestbike | 0x906000 | 1 |  | not opened by a name in the code |
| multiclient.mnu | idd_multi_pit | 0xa01000 | 14 | 0xb9890 | BACK, EVENTINFO, GARAGE, JOIN, REPLAY, RESULTS, SETTINGS, TOTRACK, TRACKINFO |
| multiclient.mnu | idd_race_entries | 0xa02000 | 1 | 0xb5930 |  |
| multiclient.mnu | idd_multi_hud | 0xa03000 | 6 | 0xf7740 | EDIT |
| multiclient.mnu | idd_race_info | 0xa04000 | 43 | 0xb89e0 | ADMIN, GATECHOOSE, PRACTICESTART, PREQUALIFYSTART, QUALIFYPRACTICESTART, QUALIFYSTART, RACE1START, RACE2START, RESETTRACK, WARMUPSTART |
| multiclient.mnu | idd_race_info2 | 0xa05000 | 40 | 0xb89e0 | ADMIN, GATECHOOSE, PRACTICESTART, PREQUALIFYSTART, QUALIFYPRACTICESTART, QUALIFYSTART, RACE1START, RACE2START, RESETTRACK, WARMUPSTART |
| multiclient.mnu | idd_chat | 0xa06000 | 4 | 0x8c920 | CHATTEXT, CLIENTS |
| multiclient.mnu | idd_race_practice | 0xa07000 | 1 | 0xb67d0 |  |
| multiclient.mnu | idd_race_analysis | 0xa08000 | 2 | 0xb7170 | RIDER |
| multiclient.mnu | idd_chatswitch | 0xa09000 | 1 | 0x8cd70 | CHAT |
| multiclient.mnu | idd_race_results | 0xa0a000 | 4 | 0xb4fc0 | EXPORT, PULL, PULL2 |
| multiclient.mnu | idd_race_startinggrid | 0xa0b000 | 1 |  | not opened by a name in the code |
| multiclient.mnu | idd_race_classification | 0xa0c000 | 3 | 0xb5c90 |  |
| multiclient.mnu | idd_raceexit | 0xa0d000 | 6 | 0xb8950 | NO, YES |
| multiclient.mnu | idd_clients | 0xa0e000 | 6 | 0x8b6f0 | EJECT, KICK, LIST, SETUPSHARE |
| multiclient.mnu | idd_setupshare | 0xa0f000 | 7 | 0x8af60 | CANCEL, LIST, OK |
| multiclient.mnu | idd_race_penalties | 0xa10000 | 1 | 0xb8450 |  |
| multiclient.mnu | idd_poll | 0xa11000 | 6 | 0x8be80 | NO, YES |
| multiclient.mnu | idd_poll_hud | 0xa12000 | 4 |  | not opened by a name in the code |
| multiclient.mnu | idd_chat_history | 0xa13000 | 1 |  | not opened by a name in the code |
| multiclient.mnu | idd_race_ideallaptime | 0xa14000 | 2 | 0xb7bf0 |  |
| multiclient.mnu | idd_gatechoose | 0xa15000 | 6 | 0xa7fa0 | CURGATE, DONE |
| multijoin.mnu | idd_multi_lan | 0xb01000 | 9 | 0xab4f0 | FILTER, FILTEREMTPY, FILTERMISSINGCONTENTS, HOST, REFRESHLIST, SERVERINFO, SESSIONLIST |
| multijoin.mnu | idd_multi_world | 0xb02000 | 11 | 0xab4f0 | FILTER, FILTEREMTPY, FILTERMISSINGCONTENTS, HOST, REFRESHLIST, SERVERINFO, SESSIONLIST |
| multijoin.mnu | idd_serverinfo | 0xb03000 | 25 | 0xaa220 | CLOSE, JOIN, SPECTATE |
| multijoin.mnu | idd_serverinfo4 | 0xb04000 | 25 | 0xaa220 | CLOSE, JOIN, SPECTATE |
| multijoin.mnu | idd_serverinfo2 | 0xb05000 | 16 | 0xaa220 | CLOSE, JOIN, SPECTATE |
| multijoin.mnu | idd_serverinfo3 | 0xb06000 | 16 | 0xaa220 | CLOSE, JOIN, SPECTATE |
| multijoin.mnu | idd_trackerror | 0xb07000 | 5 | 0xab110 | CLOSE |
| multijoin.mnu | idd_bikeserror | 0xb08000 | 5 | 0xab290 | CLOSE |
| multijoin.mnu | idd_server_browser | 0xb09000 | 9 | 0xad920 | BACK, BIKECHOOSE, JOIN, LOCAL, SPECTATE, WORLD |
| multijoin.mnu | idd_worldconnection | 0xb0a000 | 4 | 0xaea30 | CANCEL |
| hostsetup.mnu | idd_host_setup | 0xc01000 | 20 | 0xa8900 | BACK, BANDWIDTH, CONTINUE, LOCATION, MAXCLIENT, MAXPING, RATING, SESSIONNAME |
| hostsetup.mnu | idd_race_setup | 0xc02000 | 10 | 0x1112c0 | BACK, BIKECHOOSE, CATEGORY, CHANGETRACK, START |
| hostsetup.mnu | idd_host_racesetup | 0xc03000 | 43 | 0x10f220 | ADD, BIKERESETDELAY, CONDITIONS, CRASHMODE, DAMAGE, DISABLECOLLISIONS, FORCECOCKPIT, LIMITEDTYRESETS, NOAIDS, PRACTICE, PREQUALIFY, QUALIFYPRACTICE, QUICKRACE, RACE, RACEEXTRALAPS, RACELENGTHFORMAT, REALISTIC, REMOVE, SI |
| export.mnu | idd_export_save | 0xd01000 | 8 | 0x2d6c0 | CANCEL, EXPORTNAME, LIST, OK |
| export.mnu | idd_export_overwrite | 0xd02000 | 6 | 0x2d5f0 | NO, YES |
| export.mnu | idd_setup_export | 0xd03000 | 8 | 0xa18a0 | CANCEL, EXPORTNAME, LIST, OK |
| export.mnu | idd_setup_export_overwrite | 0xd04000 | 6 | 0xa1780 | NO, YES |
| testday.mnu | idd_testingday_pit | 0xe01000 | 13 | 0xe1560 | BACK, EVENTINFO, GARAGE, JOIN, REPLAY, RESULTS, SETTINGS, TOTRACK, TRACKINFO |
| testday.mnu | idd_testingday_info | 0xe02000 | 22 | 0xe1030 | ADMIN, RESETTRACK |
| testday.mnu | idd_testingday_results | 0xe03000 | 3 | 0xdeed0 | EXPORT, PULL |
| straightrhythm.mnu | idd_straightrhythm_testing_pit | 0xf01000 | 15 | 0xd9c20 | BACK, EVENTINFO, GARAGE, PHOTO, REPLAY, RESULTS, SETTINGS, TOTRACK, TRACKINFO, TRAINER |
| straightrhythm.mnu | idd_straightrhythm_pit | 0xf02000 | 14 | 0xdd120 | BACK, EVENTINFO, GARAGE, JOIN, REPLAY, RESULTS, SETTINGS, TOTRACK, TRACKINFO |
| straightrhythm.mnu | idd_straightrhythm_eventinfo | 0xf03000 | 9 | 0xdcc20 | ADMIN, GATECHOOSE, RESETTRACK |
| straightrhythm.mnu | idd_straightrhythm_info | 0xf04000 | 20 | 0xdcc20 | ADMIN, GATECHOOSE, RESETTRACK |
| straightrhythm.mnu | idd_straightrhythm_laps | 0xf05000 | 4 | 0xd93f0 |  |
| straightrhythm.mnu | idd_straightrhythm_results | 0xf06000 | 3 | 0xdaa00 | PULL, PULL2 |
| straightrhythm.mnu | idd_straightrhythm_practiceclassification | 0xf07000 | 1 |  | not opened by a name in the code |
| straightrhythm.mnu | idd_straightrhythm_practiceruns | 0xf08000 | 1 | 0xdc580 |  |
| straightrhythm.mnu | idd_straightrhythm_races | 0xf09000 | 1 | 0xd93c0 |  |
| straightrhythm.mnu | idd_straightrhythm_raceruns | 0xf0a000 | 2 | 0xd93c0 |  |

## 2. Pages and game flow

Groups of pages (table 0x395aa0, 0x18 each: name, open, close): 1 `ui`, 2 `race`, 3 `spectate`. The number of open ones is at 0x4cf9a8, each 0x254 from 0xe55ca0. Opening `race` or `spectate`
connects, to a server or to the game's own host; going back from its first page disconnects and ends the event. So with only `ui` open nothing is connected: that is what the SDK calls the main menu.

Pressing a button yourself: call the function of its page with (any menu, 9, 0, "ID_..."). On the page for riding alone (0x1198f0) ID_START takes the track from 0x5501dc, its number in the list of installed
tracks, and the rest from what the page read from profile.ini when it opened (0x11a500). To the pit: 0xf1fc0, ID_TOPIT. Out of the event: 0xe3300, ID_YES. Onto the track: 0xe2650, ID_START.

Every group remembers the pages it came by (count at +0x20, 0x1c each from +0x24, up to 20). The end of an event (0xec560) goes back to the last one whose page has a rank above 0, such as `main_menu`;
`testing_setup` has 0. If there is none, the game closes. 0xec9e0 forgets them all, so open `home/main_menu` with it and go on with 0xec250, which remembers. **(seen)**

Page table 0x3954f0, stride 0x28: name, open(argument), frame, close, int back rank, int music (1 on, 0 keep, -1 off). Page number 1 = first entry.

| No. | Page | open | frame | close | rank | music |
|---|---|---|---|---|---|---|
| 1 | splash | 0xd9310 | 0xd93c0 | 0xd93d0 | -1 | 1 |
| 2 | home | 0xead10 | 0xd93c0 | 0xeadc0 | 1 | 1 |
| 3 | viewer | 0xeb0e0 | 0xeb0b0 | 0xeb1f0 | 1 | 1 |
| 4 | pit | 0x8d880 | 0xd93c0 | 0x8da20 | 0 | 0 |
| 5 | background | 0x8ae90 | 0xd93c0 | 0x8af40 | 0 | 0 |
| 6 | chat | 0x8ce80 | 0xd93c0 | 0x8d0b0 | 0 | 0 |
| 7 | main_menu | 0xa9f30 | 0xd93c0 | 0xaa0a0 | 1 | 1 |
| 8 | settings | 0xd7ff0 | 0xd8550 | 0xd91b0 | 0 | 0 |
| 9 | multisetup | 0xaebb0 | 0xd93c0 | 0xaef80 | 1 | 1 |
| 10 | world_connection | 0xebf10 | 0xd93c0 | 0xec010 | -1 | 1 |
| 11 | multi_world | 0xb2490 | 0xd93c0 | 0xb26b0 | 1 | 1 |
| 12 | hostsetup | 0xa9580 | 0xd93c0 | 0xa9630 | 0 | 1 |
| 13 | time_trial | 0xe6b40 | 0xd93c0 | 0xe6f20 | 1 | -1 |
| 14 | profiles | 0xb3d90 | 0xb41c0 | 0xb4220 | 0 | 1 |
| 15 | view_replay | 0xebb10 | 0xebc20 | 0xebd10 | 0 | 1 |
| 16 | best_laps | 0x8eb50 | 0xd93c0 | 0x8ecc0 | 0 | 1 |
| 17 | multi_pit | 0xbaef0 | 0xd93c0 | 0xbb400 | 1 | -1 |
| 18 | testing_setup | 0x11a500 | 0xd93c0 | 0x11aa10 | 0 | 1 |
| 19 | setup | 0xa6640 | 0xa6d70 | 0xa6db0 | 0 | 0 |
| 20 | setup_test | 0xa7ae0 | 0xd93c0 | 0xa7f50 | 0 | 0 |
| 21 | replay | 0xc30f0 | 0xc3b60 | 0xca200 | 0 | -1 |
| 22 | connection | 0x95d30 | 0xd93c0 | 0x961f0 | -1 | -1 |
| 23 | data_mismatch | 0x96a50 | 0xd93c0 | 0x96b00 | 0 | 0 |
| 24 | mtrack | 0xf6640 | 0xf5fc0 | 0xf6fc0 | 0 | -1 |
| 25 | mtrackm | 0xfbed0 | 0xfb970 | 0xfce80 | 0 | -1 |
| 26 | multi_racesetup | 0x112640 | 0xd93c0 | 0x1133f0 | 0 | 1 |
| 27 | bike_choose | 0x944b0 | 0xd93c0 | 0x946f0 | 0 | 1 |
| 28 | bike_info | 0x94f10 | 0xd93c0 | 0x94fc0 | 0 | 1 |
| 29 | gate_choose | 0xa8720 | 0xd93c0 | 0xa88c0 | 0 | 1 |
| 30 | password | 0xb2a50 | 0xd93c0 | 0xb2b00 | -1 | 0 |
| 31 | photo | 0x8dea0 | 0x8dda0 | 0x8e2e0 | 1 | 1 |
| 32 | testingday_pit | 0xe2260 | 0xd93c0 | 0xe25e0 | 1 | -1 |
| 33 | straightrhythm_pit | 0xde630 | 0xd93c0 | 0xded60 | 1 | -1 |
| 34 | errorpage | 0xaa150 | 0xd93c0 | 0xaa200 | 0 | 0 |

Page state (live): depth 0x4cf9a8; places 0xe55ca0, 0x254 each: root (1 ui, 2 race, 3 spectate) +0, number of pages in the path +4, page numbers +8, rank +0x18, argument +0x1c, history count +0x20, history 20 x 0x1c +0x24. Root table 0x395aa0, stride 0x18: name, enter, leave (race 0x5fef0 / 0x60540, spectate 0x60340 / 0x60540).

| Function | Does |
|---|---|
| 0xec250(path, argument) | go to a page, the old one goes to the history |
| 0xec430(path, argument) | replace the last page |
| 0xec310() | settings on top of the page |
| 0xec560() | back; at the very end it sets 0x4cf9ac and the game ends |
| 0xec7a0(root, path, argument) | start a new root, e.g. "race", "connection", 0 = enter the event |
| 0xec9e0(path, argument) | start the current root again with this page |
| 0xecb00() | close all pages |

Known paths: home/main_menu, home/settings, home/profiles, home/best_laps, home/viewer, home/view_replay, home/testing_setup, home/multisetup, home/multi_racesetup, home/hostsetup, home/bike_choose (0 test, 1 host, 2 join, 3 change, 4 menu, 5 pit), pit/time_trial, pit/setup, pit/settings, pit/photo, pit/straightrhythm_pit, mtrack 1, setup_test, replay 0/1/3/5, background/settings, background/errorpage.

### Event settings block 0xe55a60 (0x21c bytes, given to message 785; values live)

| Offset | Type | Meaning |
|---|---|---|
| +0x64 / +0x84 | text | track id / layout id |
| +0xc4, +0x128 | text | category and class texts (guess) |
| +0x18c | int | damage |
| +0x190 | int | rider crash mode |
| +0x19c | float | ground deformation scale |
| +0x1ac | int | realistic weather |
| +0x1b0 | int | sky: 0 clear, 1 cloudy, 2 rain |
| +0x1b4 | float | track wetness (track_conditions) |
| +0x1b8 | int | temperature |
| +0x1bc / +0x1c0 | int | wind direction / speed |
| +0x1e0 / +0x1e4 | int | reset type / time |

Running event: track 0xe627e0 (live), layout 0xe62800, damage 0xe62908, crash mode 0xe6290c, deformation 0xe62918, no aids 0xe62928, limited tyre sets 0xe6292c (guess), lean help forced 0xe6293c, event kind 0xe62948 (0 = offline).

Test page choices: track number 0x5501dc, category 0x5501e0, damage 0x5501d8, crash mode 0x5501c8, deformation 0x55015c, realistic 0x550244, sky 0x5501d0, temperature 0x550154, wind 0x550158 and 0x5501d4, wetness 0x5500e8.

Race page choices (0x112640, all from profile.ini [ui]): damage 0x54fff0, rider_crash_mode 0x54ffdc, disable_collisions 0x54ff28, deformation_scale 0x54ff60, reset_type 0x550064, race_weather_realistic 0x550068, race_weather_conditions 0x54ffe4, race_temperature 0x54ff4c, race_wind_direction 0x54ff5c, race_wind_speed 0x54ffec, race_track_conditions 0x54ff2c, race_forcecockpit 0x54ff48, race_noaids 0x54ff58, race_limitedtyresets 0x54ffd8, race_openpractice 0x4cfe14, race_format 0x54ff6c, race_quickrace 0x54ffd4, race_practicelength 0x50feb8, race_prequalifylength 0x54ff40, race_qualifypracticelength 0x54ff38, race_warmuplength 0x54ff54, race_sightinglap 0x54ffe8, race_length 0x54ff64, race_minutes 0x550074, race_laps 0x54ff68, race_extra_laps 0x54ff3c, race_length_format 0x54ff50, category 0x550000, track number 0x54fffc.

### Pause panel 0xf1fc0 (dialog test_panel)

Shown: 852(1), 64, 738(1), engine sounds off 0x4f4d0, 0x3cb20, 696, 747, 761(.,1), 949, 706(1), pointer on. ID_CONTINUE: 852(0), 64, 738(0), 0x4f480, 695, 746, 761(.,0), 948, pointer off, hide menu. ID_TOPIT: 745, 761(.,2), 947, 570(bike), 852(0), 0xec560(). ID_REPLAY: page "replay". ID_SETTINGS: page "background/settings".

### Loading

0x62d10(out item, out number) loads one piece per frame and returns the step: 0 waiting, 1 track data, 2 init, 3 bike data, 4 tyre data, 5 bikes and gear (item 0 bike, 1 rider, 2 animation, 3 boots, 4 helmet, 5 stand, 6 tyres; number = index in the content list), 6 track graphics, 7 misc, 8 bike graphics, 9 race data, 10-18 exchange with the session. Message 846 state 4 = ready.

### Content lists (pointer, stride, count)

| List | Pointer | Stride | Count | Fields |
|---|---|---|---|---|
| tracks (live) | 0x109de98 | 0x4c4 | 0xf43298 | id +0, name +0x20, short name +0x60, length +0xa4, picture +0xb0, map +0x1b4, author +0x2b8, layout +0x33c, category +0x35c, root folder +0x37c |
| track categories (live) | 0xf4edb8 | 0x68 | 0xf4ee08 | name +0 |
| bikes (live) | 0xf4ede8 | 0x4334 | 0xf48218 | id +0, category +0x24, name +0xe8, short name +0x128, engine type +0x3d4, root folder +0x4c0 |
| riders (live) | 0xf3dc68 | 0x1224 | 0xf3dc60 | id +0, name +0x84 |
| helmets (live) | 0xf3dc70 | 0x268 | 0xf3dc64 | id +0, name +0x84 |
| boots (live) | 0xf4edb0 | 0x208 | 0xf3db58 | id +0, name +0x84 |
| animations (count live) | 0xf3e220 | 0x354 | 0x109de8c | name +0x40 |
| tyres (live) | 0xf48618 | 0x608 | 0x109decc | id +0, name +0x84 |
| classes (live) | 0xf3db38 | 0x234 | 0xf3dc98 | id +0, name +0x20, its categories: count +0xa4, list +0xa8 (0x20 each) |
| protections (count live) | 0xf432a8 | | 0x106bb28 | |
| rider archives in mods | 0xf3dc48 | 300 | 0xf3dc80 | name +0, root +0x20 |

Scan order at start (0xef130, calls 0xef5ae-0xef82e; each first for the game folder, then for the mods folder): 0x2460 tracks, 0x1ccd0 tyres, 0x1b660 rider archives, 0x3100 bikes, 0x3fa0 classes, 0x171f0 bike paints, 0x17820 bike fonts, 0x17e50 helmets, 0x18230 helmet paints, 0x18890 goggles, 0x18f30 helmet cameras, 0x1bca0 riders, 0x19200 suits, 0x1ace0 rider fonts, 0x1b2f0 animations, 0x19c70 boots, 0x19fe0 boot paints, 0x1a640 gloves, 0x1c010 protections, 0x1c320 protection paints. Freed in 0xf16f0.

## 3. Settings

### profile.ini (loader 0xecc20, saver 0xd5fa0), 111 keys, live address

"Takes effect" was worked out from which code reads the value, it was not tried: "at once" = drawing, camera or track code reads it, "message" = has to be sent, "start" = used when an event or the game starts.

| Section | Key | Address | Type | Takes effect |
|---|---|---|---|---|
| info | name | 0xe55290 | text | start of an event |
| info | race_number | 0xe552b0 | int | start of an event |
| info | suit_name | 0xe552b4 | text | start of an event |
| input | controller_profile | 0xe553d8 | text | start or settings page |
| gfx (default from mxbikes.ini gfx_default) | x | 0xe55760 | int | message 61, end of the frame |
| gfx (default from mxbikes.ini gfx_default) | y | 0xe55764 | int | message 61, end of the frame |
| gfx (default from mxbikes.ini gfx_default) | bpp | 0xe55768 | int | message 61, end of the frame |
| gfx (default from mxbikes.ini gfx_default) | fullscreen | 0xe5576c | int | message 61, end of the frame |
| gfx | refresh | 0xe55770 | int | message 61, end of the frame |
| gfx | multisample | 0xe55774 | int | message 61, end of the frame |
| gfx | vsync | 0xe55778 | int | message 61, end of the frame |
| gfx | display_ratio | 0xe5577c | int | message 62 |
| gfx | texturesize | 0xe55780 | int | message 67 (0xd7870) |
| gfx | texturefilter | 0xe55784 | int | message 67 (0xd7870) |
| gfx | anisotropic | 0xe55788 | int | message 67 (0xd7870) |
| gfx | drawdistance | 0xe5578c | float | at once on track |
| gfx | detail_bias | 0xe55790 | float | message 67 (0xd7870) |
| gfx | terrain_detail_bias | 0xe55794 | float | message 67 (0xd7870) |
| gfx | 3d_grass | 0xe55798 | int | message 67 (0xd7870) |
| gfx | marbles_disable | 0xe5579c | int | message 67 (0xd7870) |
| gfx | map_shadow_disable | 0xe557a8 | int | message 67; also read by the test page |
| gfx | shadow_disable | 0xe557ac | int | message 67 (0xd7870) |
| gfx | shaders_disable | 0xe557a0 | int | message 67 (0xd7870) |
| gfx | reflection_disable | 0xe557a4 | int | message 67 (0xd7870) |
| gfx | screens_disable | 0xe557b0 | int | message 67 (0xd7870) |
| gfx | hdr_enable | 0xe557b4 | int | message 67 (0xd7870) |
| bike | (class) | 0xe55520 | text | start of an event |
| tyres | (bike id) | 0xe55560 | text | start of an event |
| paint | (bike id) | 0xe55580 | text | start of an event |
| bike_font | (bike id) | 0xe555a0 | text | start of an event |
| rider | (bike id) | 0xe555c0 | text | start of an event |
| helmet | (bike id) | 0xe555e0 | text | start of an event |
| helmet_paint | (bike id) | 0xe55600 | text | start of an event |
| goggles_paint | (bike id) | 0xe55620 | text | start of an event |
| info | helmet_cam | 0xe55640 | text | start of an event |
| suit_font | (bike id) | 0xe55680 | text | start of an event |
| boots | (bike id) | 0xe556a0 | text | start of an event |
| boots_paint | (bike id) | 0xe556c0 | text | start of an event |
| gloves_paint | (bike id) | 0xe556e0 | text | start of an event |
| info | protection | 0xe55700 | text | start of an event |
| protection_paint | (protection id) | 0xe55720 | text | start of an event |
| riding_style | (bike id) | 0xe55740 | text | start of an event |
| sound | master_volume | 0xe557b8 | float | message 669 |
| sound | ui_volume | 0xe557bc | float | message 252 |
| sound | music_volume | 0xe557c0 | float | message 702 |
| sound | brakes_volume | 0xe557c4 | float | at once (track pages) |
| sound | aero_volume | 0xe557c8 | float | not checked |
| sound | remotebikes_volume | 0xe557cc | float | not checked |
| sound | pit_environment_sounds | 0xe557d0 | int | at once |
| misc | units | 0xe557d4 | int | at once |
| misc | date | 0xe557d8 | int | at once |
| misc | skip_intro | 0xe557dc | int | start |
| misc | disable_driving_chat | 0xe557e4 | int | at once |
| misc | track_help | 0xe557e0 | int | at once |
| misc | flags | 0xe557e8 | int | at once |
| misc | hide_names | 0xe557ec | int | at once |
| net | connection | 0xe55840 | int | start or settings page |
| autochat | (number) | 0xe55844 | text | start of an event |
| view | fov | 0xe559dc | float | at once (camera 0xb6b0) |
| view | tilt_vr | 0xe559e0 | float | at once (camera 0xb6b0) |
| view | tilt | 0xe559e0 | float | at once (camera 0xb6b0) |
| view | pitch_vr | 0xe559e4 | float | at once (camera 0xb6b0) |
| view | pitch | 0xe559e4 | float | at once (camera 0xb6b0) |
| view | mode | 0xe55a0c | int | at once (camera 0xb6b0) |
| view | shiftmul_lat | 0xe559e8 | float | at once (camera 0xb6b0) |
| view | shiftmul_vert | 0xe559ec | float | at once (camera 0xb6b0) |
| view | shiftmul_long | 0xe559f0 | float | at once (camera 0xb6b0) |
| view | dynamic_shift | 0xe559f4 | int | at once (camera 0xb6b0) |
| view | corner_anticipation | 0xe559f8 | int | at once (camera 0xb6b0) |
| view | corner_anticipation_scale | 0xe559fc | float | at once (camera 0xb6b0) |
| view | lean_heading_scale | 0xe55a00 | float | at once (camera 0xb6b0) |
| view | free_look | 0xe55a04 | int | at once (camera 0xb6b0) |
| view | free_look_input | 0xe55a08 | int | at once (camera 0xb6b0) |
| view | show_HUD | 0xe55a10 | int | at once (camera 0xb6b0) |
| view | show_riderstand | 0xe55a14 | int | at once (camera 0xb6b0) |
| ext_view | mode | 0xe55a18 | int | at once (camera 0xb6b0) |
| ext_view | dynamic | 0xe55a1c | int | at once (camera 0xb6b0) |
| ext_view | follow_bike | 0xe55a28 | int | at once (camera 0xb6b0) |
| ext_view | corner_anticipation | 0xe55a20 | int | at once (camera 0xb6b0) |
| ext_view | free_look | 0xe55a24 | int | at once (camera 0xb6b0) |
| ext_view | distance | 0xe55a2c | float | at once (camera 0xb6b0) |
| ext_view | height | 0xe55a30 | float | at once (camera 0xb6b0) |
| ext_view | latoffset | 0xe55a34 | float | at once (camera 0xb6b0) |
| sim | air_steer_reverse | 0xe557f4 | int | with the next inputs on track (0x6d000) |
| sim | air_riderlrlean | 0xe557f0 | int | with the next inputs on track (0x6d000) |
| aids | autoshift | 0xe557f8 | int | with the next inputs on track (0x6d000) |
| aids | brakehelp | 0xe557fc | int | with the next inputs on track (0x6d000) |
| aids | tractionhelp | 0xe55800 | int | with the next inputs on track (0x6d000) |
| aids | autoriderfblean | 0xe55804 | int | with the next inputs on track (0x6d000) |
| aids | autoriderlrlean | 0xe55808 | int | with the next inputs on track (0x6d000) |
| aids | autoriderdab | 0xe5580c | int | with the next inputs on track (0x6d000) |
| aids | autoridersit | 0xe55810 | int | with the next inputs on track (0x6d000) |
| aids | leanhelp | 0xe55814 | int | with the next inputs on track (0x6d000) |
| aids | leanhelp_scale | 0xe55818 | float | with the next inputs on track (0x6d000) |
| aids | shifthelp | 0xe5581c | int | with the next inputs on track (0x6d000) |
| aids | autoclutch | 0xe55820 | int | with the next inputs on track (0x6d000) |
| aids | autotyreschange | 0xe55824 | int | with the next inputs on track (0x6d000) |
| aids | stabilityhelp | 0xe55828 | int | with the next inputs on track (0x6d000) |
| aids | stabilityhelp_scale | 0xe5582c | float | with the next inputs on track (0x6d000) |
| hardcore | directsteer | 0xe55830 | int | with the next inputs on track (0x6d000) |
| hardcore | directsteer_maxtorque | 0xe55834 | float | with the next inputs on track (0x6d000) |
| hardcore | directsteer_maxtorque2 | 0xe55838 | float | with the next inputs on track (0x6d000) |
| hardcore | directsteer_maxangle | 0xe5583c | float | with the next inputs on track (0x6d000) |
| misc | showfps | 0xe559d4 | int | at once |
| testing | trainer | 0xe55a38 | int | at once on track (0xf5fc0, 0xf31f0) |
| testing | trainer_lead | 0xe55a3c | float | at once on track (0xf5fc0, 0xf31f0) |
| testing | groove_multiplier | 0xe55a40 | float | at once on track (0xf5fc0, 0xf31f0) |
| testing | wet_multiplier | 0xe55a44 | float | at once on track (0xf5fc0, 0xf31f0) |
| testing | deformation_multiplier | 0xe55a48 | float | not checked |
| testing | reset_type | 0xe55a4c | int | start of a test event |
| testing | reset_time | 0xe55a50 | int | start of a test event |

All number values above were read live and are plausible; texts were not looked at.

### global.ini (user folder), read in 0xef130

| Section, key | Address | Note |
|---|---|---|
| mods folder | 0xe54b44 | also in mxbikes.ini |
| cache folder / textures / models | 0xe54c48 / - / 0xe54d4c | |
| profile lastprofile / nickname | 0xe552d4 / 0xe54d54 | texts of the player, do not send anywhere |
| core texture_quality | 0xe54a24 | |
| core mouse_sensitivity, mouse_deadzone, mouse_linearity, mouse_smooth | messages 724-727 | |
| core freelook_joystick_name, _center, _range | - / 0xe5499c / 0xe55c80 | |
| core replay (MB, 40, at most 512) | 0xe54994 | |
| core bike_shadow (512) / bike_reflections (128) | 0xe54990 / 0xe54018 | |
| edit groove / deformation | 0xe549a0 / 0xe54368 | |
| debug physics / links / render_stats | 0xe5436c / 0xe53f04 / 0xe55c84 | netcode, netlag, netquality: closed |
| ui language | message 248 | |

mxbikes.ini: [mods] folder, [cache] folder, [sound] driver, max_sounds, efx (message 670), [gfx_default]; [master] closed.
core.ini (0x133e50, start only): [hacks] colormipmaps nopbuffer norendertotexture nopbo nofbo novbo force32ib interleavedvb interleavedvbpadding mapvb; [framerate] cap (0x566778 ms, 0x565cfc on, live); [screenshot] format (0x565ffc: 0 TGA, 1 JPG); [hrs] width 0x565ff8, height 0x566274, multisample 0x565d1c (live); [display] monitor, setup; [input] ffupdateperiod ledsupdateperiod ffspring; [windows] compatibility.
Screens file (name in core.ini [display] setup, reader 0x22ef40): primary/screen_distance 0x5836c0, screen_width c4, screen_height c8, width cc, height d0; global/angle_x d4, angle_y d8; count 0x5836dc; monitors from 0x5836e0, stride 0x148: display +0, res_x +4, res_y +8, bpp +0xc, refresh +0x10, multisample +0x14, width +0x18, height +0x1c, pos_x +0x20, pos_y +0x24, shift_x +0x28, shift_y +0x2c, shift_z +0x30, angle_x +0x34, angle_y +0x38. These are the 22 "screens" settings of coverage.md.
Test start file (-testing, -set params file; 0xef130): [bike] bike_id paint bike_font rider helmet helmet_paint goggles_paint helmet_cam suit_paint suit_font boots boots_paint gloves_paint protection protection_paint riding_style; [track] track_id track_layout; [settings] damage weather_realistic weather_conditions temperature wind_direction wind_speed track_conditions.

## 4. Files

0x1572b0(out handle, path), 0 = ok. Order: (1) files kept in memory, 0x396748; (2) closed: check of the game's own archives; (3) loose file relative to the game folder; (4) archive named like the nearest parent folder (0x157080). The mods folder is not part of the lookup: the game scans both folders and asks for full paths.

| Address | Meaning |
|---|---|
| 0x396748 / 0x396750 | files in memory, 0x130 each: used +0, name +4, int 1 = loose file +0x108, file time +0x110 (for a loose file), size +0x118, data +0x120, last use counter +0x128 (live) / places (3, live; set by 0x156f20). It is a cache of the last three files that were closed (0x157f90): the oldest is freed for the next one, with the game's own free. So it is no place for files of a mod |
| 0x396758 | table of open files; object 0x128: data +0, size +8, position +0xc, from memory +0x10, name +0x14, times +0x118 +0x120. The whole file is in memory once open |
| 0x396780 | table of open listings (messages 781-783) |
| 0x566c60 | 10 open cfg files, 0x118 each: used +0, name +4, file handle +0x108, locale +0x110 |

Reading: 0x158250 int word, 0x158290 float word, 0x1582d0 word, 0x158310 line, 0x158360 at the end, 0x158390 seek, 0x158420 read, 0x158470 size, 0x157f90 close. List: 0x158570(out list, folder, extension or "/", out name).
Config choke points: cfg 0x156580(index, out text, path) under 0x156840 text, 0x1568e0 / 0x156a70 whole numbers, 0x156ae0 / 0x156cc0 numbers (values split at commas). ini 0x285e60(file, section, key, out, size) under 0x2861c0 and 0x286110; `;` starts a comment.
Not through 0x1572b0 (plain fopen): ghosts 0x11da30 0x11dc20, replays 0x12f1d0 0x12ffc0, texture cache 0x256600 0x2568f0 0x256fc0 0x257670, controls.txt 0x28cc20, joystick calibration 0x293e90.
Files per profile (user folder, profiles\<name>\): profile.ini, profile.ini.bak, calib.txt, controls.txt, trainers\*.trn.
Ghost file: "GHS", int 2, 10 bytes key text, int version (6), int header size (0x57c, older 0x53c), header, int count, int bytes, data. One entry: float time, short size, state, short size.

## 5. Main loop, time, threads

Start 0x1366e0, options 0x1360f0 and 0x133610, setup 0x133e50, loop 0x1367f0, one frame 0x135ca0(dt), end 0x135e20.
Frame order: input 0x28d880, network, renderer begin 0x243680, menu input 0x200190, 0x243ca0, game frame 0x27490(dt, 0, 1) = 0xf11f0, sound 0x289ef0, video 0x11ffc0, menu drawing 0x200540, debug lines 0x134780, net graph, screenshot if 0x565e28, swap 0x25aa50, new screen mode 0x135ed0.
Game event function 0x27490(a, b, code), table 0x27734: 0 start 0xef130, 1 frame 0xf11f0, 2 end 0xf16f0, 3 menu event 0xf18e0, 4 0xf1ac0, 5-0x17 session callbacks (closed: network), 0x18 inputs and aids 0x6d000, 0x19 0x6e180, 0x1a-0x26 session changes, 0x27 change bike 0x5fe10, 0x28-0x2b session, 0x2c event end 0x71d00, 0x2d, 0x2e dedicated server.
Clock: timeGetTime; game clock 0xe54384 ms, last step 0xe54388 ms (live).
Threads: the import table holds no function that starts a thread (no CreateThread, no _beginthread). Everything of the game runs on the main thread. Other threads belong to OpenAL (soft_oal.dll), DirectInput, the graphics driver and Steam.
Random numbers: seed 0x39268c, next = (x * 0x41c64e6d + 0x3039) % 0x7fffffff, set by 0x268230 from the clock at start.
Command line: -testing, -set name value (known names: params, profile), -log file, -consoleout, -vr, -vro, -vrs, -mod name (stored at 0x566280, no reader found); -dedicated, -clientport, -connect, -directconnect, -restrictlog: closed.

## 6. Not found out

- Editbox flag +0x24 (message 281) and list flag +0xe0 (message 297); values 1-4 of the edit box event 0x11.
- No function that restarts a test ride; leaving and starting again with the same block is the way seen so far.
- Whether tracks, bikes and gear can be scanned again without trouble (nothing tried; the old lists are not freed by the scanners).
- Whether a .mnu file can be read later into a free place while menus are open (0x2039f0 is only called at start).
- Block +0xc4 and +0x128 of the event settings; most of 0xe62910-0xe62944.
- When the wind and other-bikes volumes and the deformation multiplier are read.
- Messages of the range not understood or left alone: 6, 778 (unclear); 4, 7-11, 16 (accounts, start address, net graph: closed).

