# Engine messages

> **Take this as a good lead, not as a fact.** It comes from reading beta21g's code and watching it run, and it can be wrong or incomplete. Values differ between bikes,
> tracks, settings and computers, and an update of the game can change or move anything. Try it yourself, offline, before you build on it.

What each message does, read from the game's code (beta21g). `code`: clear in the code. `seen`: confirmed in the running game. `tried`: called from a mod in the real game,
and it did that. `guess`: not sure. The others have not been tried by calling them, unless the SDK itself uses them. Argument kinds: `i` whole number, `f` decimal, `p` pointer or handle.
Messages marked closed are refused by the SDK.


## System

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 0 | `folder_user` (closed) | p | gives the user folder (where profiles, replays and logs are kept) | out text | code |
| 1 | `folder_mods_create` (closed) | p | makes the mods folder with its sub-folders and gives its path | out text | code |
| 2 | `folder_cache_create` (closed) | p | makes the cache folder and gives its path | out text | code |
| 3 | `option_get` (closed) | pp | gives the value of a command-line option set with -set name value | name, out text | code |
| 5 | `title_count_add` (closed) |  | counts one more unseen message; the window title shows (n) MX Bikes |  | code |
| 12 | `console_print` (closed) | p | prints a line to the console window and console log, if there is one | text | code |
| 13 | `console_log_file` (closed) | p | chooses the file the console lines are also written to | file | code |
| 15 | `trace_print` (closed) | p | writes a line to the trace file opened with -log | text | code |

## Random

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 17 | `random_unit(out)` | p | gives a random number from 0 to 1 | out float | code |
| 18 | `random_int` | p | gives a random whole number | out int | code |

## System

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 19 | `debug_font_set` (closed) | p | loads the font of the frame-rate, version and statistics lines | font file | code |
| 20 | `fps_show` (closed) | ii | shows or hides the frame-rate counter | on, corner (bit0 right, bit1 bottom) | code |
| 21 | `version_show` (closed) | ii | shows or hides the version text | on, corner | code |
| 22 | `render_stats_show` (closed) | ii | shows or hides the drawing statistics | on, corner | code |
| 23 | `folder_create` (closed) | p | makes a folder | path | code |
| 24 | `folder_remove` (closed) | p | removes a folder | path | guess |
| 25 | `file_delete` (closed) | p | deletes a file | path | code |
| 26 | `file_rename` (closed) | pp | renames a file | old, new | code |
| 27 | `file_exists` (closed) | p | tells whether a loose file exists (1 = yes) | path | code |
| 28 | `file_copy` (closed) | pp | copies a file (0 = done) | from, to | code |
| 29 | `screenshot` (closed) | p | saves a screenshot in a folder | folder | code |
| 30 | `screenshot_large` (closed) | p | saves a high-resolution screenshot, size from core.ini [hrs] | folder | code |
| 31 | `clipboard_set` (closed) | p | puts a text on the Windows clipboard | text | code |
| 32 | `time_now` | p | gives the current time as a number | out time | code |
| 33 | `date_parts(time,year,month,day)` | pppp | splits a time into day, month and year | time, out three numbers | code |
| 34 | `time_parts(time,hour,minute,second)` | pppp | splits a time into hour, minute and second | time, out three numbers | code |
| 35 | `quit` (closed) |  | ends the game at the end of the frame |  | code |
| 36 | `nothing_36` (closed) | ppp | only empties its outputs in this build | out text, -, out int | code |
| 37 | `nothing_37` (closed) |  | does nothing in this build |  | code |

## Ini files

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 38 | `ini_read_text(file,section,key,out)` | ppppi | reads one text value from an ini file (0 = found) | file, section, key, out text, capacity | tried |
| 39 | `ini_read_int` | pppp | reads one whole number from an ini file (0 = found) | file, section, key, out int | tried |
| 40 | `ini_read_float` | pppp | reads one number from an ini file (0 = found) | file, section, key, out float | tried |
| 41 | `ini_write_text` | pppp | writes one text value to an ini file | file, section, key, text | tried |
| 42 | `ini_write_int` | pppi | writes one whole number to an ini file | file, section, key, int | tried |
| 43 | `ini_write_float` | pppf | writes one number to an ini file | file, section, key, float | tried |

## Cfg files

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 44 | `cfg_open(out,file)` | pp | opens a cfg file with nested blocks (0 = done; at most 10 at once) | out handle, file | code |
| 45 | `cfg_read_text(cfg,out,key)` | ipp | reads one text value by path such as block/key (0 = found) | handle, out text, path format, values... | code |
| 46 | `cfg_read_int` | ipp | reads one whole number by path (0 = found) | handle, out int, path format, values... | code |
| 47 | `cfg_read_number(cfg,out,key)` | ipp | reads one number by path (0 = found) | handle, out float, path format, values... | code |
| 48 | `cfg_close(cfg)` | i | closes a cfg file | handle | code |

## Html reports

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 49 | `report_new(out,file,title)` | ppp | Begins a report page (10 slots); 55 writes it as an HTML file | out handle; file path; title | code |
| 50 | `report_text(report,size,align,format,...)` | iiip | Adds a line of text, printf style | report; size in percent; alignment (guess); format; values | code |
| 51 | `report_break(report)` | i | Adds a line break | report | code |
| 52 | `report_table(out,report,columns,widths,aligns,a,b,c)` | piippiii | Adds a table | out table number; report; columns; widths; alignments; three style numbers, the game gives 100, 100, 2 (meaning is a guess: width, size, spacing) | code |
| 53 | `report_cell(report,table,row,column,style,text)` | iiiiip | Fills one cell | report; table; row, -1 for the heading (guess); column; style; text | code |
| 54 | `report_table_title(report,table,text,size,align)` | iipii | Puts a title over a table | report; table; text; size; alignment | code |
| 55 | `report_write(report)` | i | Writes the page to its HTML file and frees it | report | code |

## Xml files

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 56 | `xml_open(file)` (closed) | p | starts a new XML text file (writes the PiBoSoXML version 1.0 root tag); not display setup | file: path of the file to write; one file at a time (file pointer 0x566c50) | code |
| 57 | `xml_begin(tag,attributes)` (closed) | pp | opens a tag that will hold other tags | tag: name; attributes: text "name,value,name,value..." | code |
| 58 | `xml_end(tag)` (closed) | p | closes a tag opened with 57 | tag: name | code |
| 59 | `xml_element(tag,attributes,values)` (closed) | ppp | writes one whole tag with attributes and values in it | tag: name; attributes: "name,value,..." text; values: the value part (list form not fully worked out) | code |
| 60 | `xml_end()` (closed) |  | Ends and closes the XML file | none | code |

## Display setup

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 61 | `window_open(width,height,bpp,fullscreen,refresh,vsync,multisample)` (closed) | iiiiiii | asks for a new window; the window and OpenGL context are made again at the end of the frame (flag 0x394e14, 0x135ed0) | width,height: pixels; bpp: colour depth; fullscreen: window mode; refresh: Hz; vsync: 0/1; multisample: samples. Stored at 0x565cf0,0x565e68,0x565ff4,0x565e60,0x565e4c,0x565cd0,0x565e44. Read only for a mod | code |

## Renderer

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 62 | `display_ratio(mode)` | i | sets the picture shape used for cameras and 2D drawing | mode: 0 from the window size, 1-5 fixed shapes (stored 0x57cbcc, result 0x57cbd0) | code |
| 63 | `vr_kind()` |  | tells which headset system is running | returns 0 none, 1 Oculus, 2 OpenVR (0x565e30) | code |
| 64 | `vr_mode(on)` | i | switches the headset between 3D view and flat screen | on: 1 = a picture per eye, 0 = flat picture (0x5844c4) | code |
| 65 | `vr_recentre()` |  | takes the present head position as straight ahead | none | code |
| 66 | `render_frame(time_ms)` | i | draws all views of the 3D scene for this frame | time_ms: the time of the frame, stored at 0x399080, used for moving parts and animation | code |
| 67 | `graphics_settings(values)` | p | gives the renderer all its quality settings | values: 19 four-byte values: texture quality, texture size, filter, anisotropy (float), detail bias (float), terrain detail bias (float), mirrors off, screens off, reflections off, shaders off, map shadows off, shadows off, wet-ground reflections off, 3D grass off, marbles off, HDR on, three mirror-view values. Copied to 0x57cb80-0x57cbc8 | code |
| 68 | `texture_cache_open(folder)` | p | turns on the folder with ready-compressed textures | folder: path ending in a backslash; its index file is main (magic CCH). The game passes <cache folder>textures\ | code |
| 69 | `sky_load(sky,angle,height,background,b_angle,b_height,b_size,colour)` | pffpfffp | loads the sky model and the background model (the far hills) and shows them; fails when a sky is already on | sky: model file; angle, height: its turn and place; background: model file or null; b_angle, b_height, b_size: its turn, place and size (names as in the track's .amb file); colour: float[3], the sky colour (0x57cc2c-34) | code |
| 70 | `sky_remove()` |  | removes the sky models | none | code |
| 71 | `ambient_set(r,g,b)` | fff | sets the colour of the light in the shade | r,g,b: floats, cut to 0..1 (0x57cc40/44/48) | code |
| 72 | `fog_set(density,r,g,b)` | ffff | sets thickness and colour of the fog and turns it on | density: float, picture fades with exp(-density*distance); r,g,b: floats (0x57cb70, 0x57cc10-18) | code |
| 73 | `track_relight()` |  | works out the light baked into the track's vertices again, from shade colour, sun colour and direction; the game sends it after a weather change (0x9a50) | none | code |
| 74 | `screen_get(width,height,multisample,mode)` | pppp | reads the size and kind of the game window | all are outputs: width and height in pixels; multisample samples (may be null); window mode (may be null) | code |
| 75 | `display_sizes_count(count)` | p | counts the screen sizes the monitor can show | count: output | code |
| 76 | `display_sizes(list,capacity)` | pi | lists the screen sizes the monitor can show | list: output, pairs width,height; capacity: how many pairs fit | code |
| 77 | `display_depths(width,height,count,list)` | iipp | lists the colour depths for one screen size | width,height: size; count: output; list: output | code |
| 78 | `display_rates(width,height,bpp,count,list)` | iiipp | lists the refresh rates for one screen size and depth | width,height,bpp: mode; count: output; list: output, Hz | code |
| 79 | `max_anisotropy(out)` | p | tells the strongest texture sharpening the graphics card can do | out: float output (0x5847e0) | code |
| 80 | `vr_screen_place(matrix,size)` | pf | places the flat 2D screen in the 3D world of the headset | matrix: 4x4 floats (0x5844fc); size: float (0x58453c) | code |

## Scene objects

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 81 | `object_load(out,file,skin,flags)` | pppi | loads a model file into the scene and makes an object | out id; file .map/.edf/.hrc (chosen by extension); skin: list of up to 10 .pnt files separated by '\|', or 0; flags: not 0 = leave out the extra layers of the materials. A flat model such as misc\pitboard\pitboard.edf is seen from one side only, this one from its -z | code |
| 82 | `object_load_part(out,file,part,skin,flags)` | ppppi | makes an object from one named model inside an .edf (the file's EXT list) | out id; file; part = model name in the file; skin list; flags as 81 | code |
| 83 | `object_load_attached(out,file,skin,parent,node,flags)` | pppipi | loads a model as a child of a node of another object | out id; file; skin list; parent object id; node name in the parent; flags as 81 | code |
| 84 | `object_load_part_attached(out,file,part,skin,parent,node,flags)` | ppppipi | 82 and 83 together | out id; file; part name; skin list; parent id; node name; flags | code |
| 85 | `object_new_helper(out)` | p | makes an empty object | out id | code |
| 86 | `object_new_sphere(out,radius,segments,colour)` | pfii | makes a sphere | as named | tried |
| 87 | `object_new_cylinder(out,radius,height,segments,colour,matrix)` | pffiip | makes a cylinder | out id; radius; height; segments; 0xrrggbb; matrix: where it sits inside its object, never 0 | code |
| 88 | `object_resize_cylinder(id,radius,height)` | iff | changes a cylinder made with 87 | as named | code |
| 89 | `object_new_box(out,x,y,z,colour,matrix)` | pfffip | makes a box | out id; full size; 0xrrggbb; matrix: where the box sits inside its object, never 0. Message 90 places the object itself | code |
| 90 | `object_set_matrix(id,matrix)` | ip | places an object | id; matrix as in messages.inc | tried |
| 91 | `object_set_position(id,x,y,z)` | ifff | changes only the position part of the object's matrix (+0x128,+0x138,+0x148) | id; position in metres. The game never sends it | tried |
| 92 | `object_delete(id)` | i | deletes an object; children stay and lose their parent | id | tried |
| 93 | `object_set_hidden(id,hidden)` | ii | hides or shows | id; 0/1 | tried |
| 94 | `object_hide_in_view(id,view)` | ii | not drawn in one view | id; view index | code |
| 95 | `object_show_only_in_view(id,view)` | ii | drawn only in one view | id; view index | code |
| 96 | `object_set_opacity(id,opacity)` | if | opacity of the whole object | id; 0..1; third argument, missing in messages.inc: 0 = the object does not hide what is drawn after it, 1 = it does (object +0x26c) | code |
| 97 | `object_receive_shadows(id)` | i | lets the moving shadows fall on this object as they do on the ground (object flag 0x400, bit 1 at +8 of every piece); no message takes it back | id. The game uses it for the start gate (0x5180); the drawing test is 0x24b960 | code |
| 98 | `object_set_frame_all(id,frame)` | ii | shows picture number <frame> in every material that has more pictures, also in the track's plants | id; frame, limited to the picture count of each texture. The game: 0 dry, 1 wet track | code |
| 99 | `material_find(out,id,name)` | pip | finds a material by name | out index; id; name | code |
| 100 | `material_add_stencil(id,material,file,glyph_width,out)` | iipip | loads a picture to be stamped onto the material's texture | id; material index; image or .spr file; width of one letter in pixels, 0 = the whole picture; out stencil index. The texture must be editable (flag 0x40) | code |
| 101 | `texture_restore_glyph(id,material,x,y,stencil)` | iiiii | puts the original pixels back under one stamp | id; material; pixel x, y from the top; stencil | code |
| 102 | `texture_stamp(id,material,x,y,stencil,glyph,blend)` | iiiiiii | stamps one letter/picture over the ORIGINAL texture, alpha of the texture kept | id; material; x; y; stencil; glyph number; blend 0 = cut at half alpha, 1 = mix by alpha | code |
| 103 | `texture_stamp_alpha(id,material,x,y,stencil,glyph,blend)` | iiiiiii | as 102 but writes alpha too | as 102. The game never sends it | code |
| 104 | `texture_stamp_raw(id,material,x,y,stencil,glyph)` | iiiiii | copies the pixels without mixing | as 102 without blend. The game never sends it | code |
| 105 | `texture_stamp_over(id,material,x,y,stencil,glyph,blend)` | iiiiiii | stamps over the CURRENT picture, so stamps add up | as 102 | code |
| 106 | `texture_patches(id,material,stencil,amount,blend)` | iiifi | draws the first part of a list of small pictures (.spr) and restores the others, alpha kept | id; material; stencil from a .spr file; amount 0..1 of the list; blend. Never sent by the game | code |
| 107 | `texture_patches_alpha(id,material,stencil,amount,blend)` | iiifi | as 106, writes alpha | as 106. Never sent by the game | code |
| 108 | `texture_patches_raw(id,material,stencil,amount)` | iiif | as 106, plain copy | as 106 without blend. Never sent by the game | code |
| 109 | `texture_patches_add(id,material,stencil,amount,blend)` | iiifi | as 106, over the current picture and without restoring | as 106. Never sent by the game | code |
| 110 | `texture_fill(id,material,rgba)` | iii | fills an editable texture with one colour | id; material; colour. Never sent by the game | code |
| 111 | `texture_restore_rect(id,material,x,y,w,h)` | iiiiii | puts the original pixels back in a rectangle | id; material; pixels from the top left. Never sent by the game | code |
| 112 | `material_set_frame(id,material,frame)` | iii | shows picture number <frame> of a texture with more pictures | as named | code |
| 113 | `material_scroll(id,material,x,y,z)` | iifff | sets the material's own light (glow) colour; messages.inc calls it material_scroll, which is wrong | id; material; colour written to material +0x20..0x28 and, when the shader has a glow map (flag 0x80), to shader +0x3c..0x44 | code |
| 114 | `material_set_offset(id,material,u,v)` | iiff | moves the texture on the surface (material +0x2c = 1, +0x30, +0x34) | id; material index; offset in texture widths. The game moves the drive chain with it (0x522d0) | code |
| 115 | `material_layer_set_frame(id,material,layer,frame)` | iiii | picture number of one extra layer of a material | id; material; layer; frame | code |
| 116 | `material_layer_set_colour(id,material,layer,r,g,b)` | iiifff | colour of one extra layer of a material | id; material; layer; colour 0..1 | code |
| 117 | `object_layer_set_frame(id,layer,frame)` | iii | 115 for every material | id; layer; frame | code |
| 118 | `object_layer_set_colour(id,layer,r,g,b)` | iifff | 116 for every material | id; layer; colour | code |
| 119 | `object_set_morph(id,channel,value)` | iif | moves a shape channel (morph) in all nodes that have one | id; channel; value on the channel's time line | code |
| 120 | `node_find(out,id,name)` | pip | finds a node/bone by name | out number; id; name | code |
| 121 | `node_set_hidden(id,node,hidden)` | iii | hides one node | as named | code |
| 122 | `node_rotate(id,node,x,y,z)` | iifff | turns a node (angles at node +0xa8) | as named | code |
| 123 | `node_move(id,node,x,y,z)` | iifff | shifts a node from its rest place (node +0xb4) | as named | code |
| 124 | `node_get_matrix(id,node,out)` | iip | reads a node's matrix | as named | code |
| 125 | `node_place(id,node,place,place_base)` | iipp | places a node by full matrix, overriding pose (node flag 0x4000) | id; node; matrix; base matrix. Never sent by the game | code |
| 126 | `node_unplace(id,node)` | ii | ends 125 | id; node. Never sent by the game | code |
| 127 | `node_layer_set_frame(id,node,layer,frame)` | iiii | lowest picture number of one of the first three material layers, for this node only (node +0x284,+0x288,+0x28c; used in 0x24e9c0) | id; node; layer 1..3; frame. Never sent by the game. | code |
| 128 | `node_set_morph(id,node,channel,value)` | iiif | 119 for one node | id; node; channel; value. Never sent by the game | code |
| 129 | `anim_load(id,file)` | ip | adds the animations of an .anm file to an object | id; file | code |
| 130 | `anim_find(id,out,name)` | ipp | finds an animation by name | id; out index; name | code |
| 131 | `anim_play(id,anim,mode)` | iii | starts an animation | id; animation; mode 1..5 | code |
| 132 | `anim_stop(id,anim)` | ii | stops it | as named | code |
| 133 | `anim_set_position(id,anim,position)` | iif | jumps to a place in the animation | id; animation; 0..1 | code |
| 134 | `anim_set_weight(id,anim,weight)` | iif | how much the animation counts | id; animation; weight | code |
| 135 | `anim_set_layer(id,anim,layer)` | iii | puts an animation on a layer; layers are made as needed | id; animation; layer number | code |
| 136 | `layer_set_weight(id,layer,weight)` | iif | how much a layer counts | as named | code |
| 137 | `ik_add(id,out,end,offset,axis,middle,root)` | ipppppp | adds a limb solver of three bones | id; out number; end bone name; offset vec3; axis vec3 or 0; middle bone; root bone | code |
| 138 | `ik_set(id,ik,mode,target,second,axis,loose)` | iiipppf | sets the goal of a limb solver | id; solver; mode 0 off, 1 point, 2 nearest reachable point on the line target-second, 3 plane through target with normal second, 4 the same plane but only when past it; target vec3; second vec3; axis vec3 or 0; looseness | code |
| 139 | `ik_mark_static` | ii | prepares a chain for another solver (never sent by the game) | object, chain | code |
| 140 | `node_set_limits(id,node,xmin,xmax,ymin,ymax,zmin,zmax)` | iiffffff | angle limits of a node, used by the limb solvers | id; node; six angles (node +0x3d8 on, +0x3dc..) | code |
| 141 | `track_set_terrain(id,columns,rows,...)` | iipffiii | builds the ground of the drawn track from the physics height grid | id; grid data from message 346 | code |
| 142 | `track_update_terrain(id,data,dirty)` | ipp | uploads the changed blocks of the first ground picture | id; data; one byte per block or 0 = all | code |
| 143 | `track_update_wetness(id,data,dirty)` | ipp | uploads the second ground picture (water) | id; data; changed flags or 0 | code |
| 144 | `track_add_marbles(id,columns,data,...,file)` | iipffiiip | creates the loose dirt lying on the ground | id; grid; ...; settings file effects\marbles\marbles.cfg | code |
| 145 | `track_update_marbles(id,data,dirty)` | ipp | uploads changed loose dirt | id; data; changed flags | code |
| 146 | `track_set_plant_blocks(id,columns,rows,block_columns,block_rows)` | iiiii | cuts the plant map in blocks so that it can be changed (0x2600c0) | track id; size of the plant map, must match; size of one block. Which value is columns and which rows was not proved | code |
| 147 | `track_update_plants(id,data,dirty)` | ipp | uploads changed plant blocks (0x260340) | track id; block data from the physics; one byte per block or 0 = all | code |
| 148 | `track_load_scenery(id,file,flag_folder)` | ipp | loads the extra scenery listed in a .scr file (keys obj%d/name, obj%d/flag ...) | id of the track; .scr file; folder of flag pictures (misc\flags\) | code |
| 149 | `track_set_wind(id,speed,direction)` | iff | wind for the flags: picks each flag's animation by speed and turns the flags (track model +0x24fc,+0x2500; used in 0x222810) | track id; speed, compared with channel%d/max_wind_speed; direction as an angle | code |
| 150 | `track_set_covered_areas(id,count,boxes)` | iip | areas under a roof, from message 370 | id; count; 0x18 bytes each | code |
| 151 | `track_set_screens(track,fov,matrix,near,far,x,r,g,b)` | ifpffffff | camera whose picture is shown live on the TV screens of the track | track id; angle; camera matrix; near; far; one value not made out; glow colour of the screens | code |
| 152 | `pnt_read_model(out,file)` | pp | reads which model a .pnt skin file belongs to | out text of 100 chars; file | code |
| 153 | `template_load(out,file,part)` | ppp | loads a model once without making an object | out template id; file; part name or 0 | code |
| 154 | `template_load_part(out,file,part)` | pppp | the same for a named part | out; file; part name | code |
| 155 | `template_free(template)` | i | frees it | template id | code |
| 156 | `object_from_template(out,template,flag)` | pii | makes an object from a template (cheap copies) | out id; template; flags | code |
| 157 | `object_from_template_attached(out,template,parent,node,flag)` | piipi | the same as child of a node | out id; template; parent id; node name; flags | code |
| 158 | `object_set_skin(id,files)` | ip | repaints an object in place with .pnt files | id; '\|' separated list | code |
| 159 | `animset_load(out,file)` | pp | loads an .anm once for more objects | out set id; file | code |
| 160 | `animset_free(set)` | i | frees it | set id | code |
| 161 | `object_add_animset(id,set)` | ii | gives an object the animations of a set | id; set id | code |

## Views

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 162 | `view_new(out)` | p | makes a view, 10 at most | out index 0..9 | tried |
| 163 | `view_set_camera(view,camera)` | ii | camera of a view (+0x30) | view; camera id | tried |
| 164 | `view_set_area(view,left,right,top,bottom,near,far)` | iffffff | part of the window and depth range | view; 0..1 of the window, top and bottom counted from its upper edge (handler 0x241d10; the view itself keeps them from the lower edge); metres | tried |
| 165 | `view_set_main(view,on)` | ii | view +0xb4: this is the view that is spread over more monitors when those are set up (0x5836dc > 0, used in 0x252e30) | view; 0/1. The game sets it for its 3D view (0xf6640, 0xfbed0) | code |
| 166 | `view_set_flipped(view,on)` | ii | mirror image (view +0xbc) | view; 0/1. Never sent by the game. | code |
| 167 | `view_set_4_3(view,on)` | ii | view +0xb8: keeps the area in a 4:3 box in the middle of a wide window (0x252e30) | view; 0/1. Never sent by the game. | code |
| 168 | `view_set_skip(view,no_wet_reflection,no_plants,no_marbles)` | iiii | leaves out expensive parts in one view | view; three 0/1 (+0x190,+0x194,+0x198). Never sent by the game. | code |
| 169 | `view_set_off(view,off)` | ii | view +8: the frame loop 0x252e30 skips the view | view; 0/1. Never sent by the game. | code |
| 170 | `view_delete(view)` | i | deletes a view | view | tried |

## Visor and lens

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 171 | `view_overlay_load(view,slot,file)` | iip | loads the look of a layer of drops on the lens | view; slot 0/1; .cfg (type 1 sprites, 2 bending drops; texture, tex0..9, threshold, factormin, factormax, factorexp, buffer_width, buffer_height, trail) | code |

## Views

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 172 | `visor_measure` (closed) | pp | adds up check numbers of a picture file of the visor | file, out bytes | code |
| 173 | `visor_size` (closed) | iip | tells how much memory a loaded overlay uses | view, layer, out bytes | code |

## Visor and lens

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 174 | `view_overlay_set(view,slot,strength,count,drops,trail_count,trails)` | iifipip | this frame's drops on the lens | view; slot; 0..1; count; 0x18 bytes each {x,y,angle,size,picture 0..1,alpha}; trail count; 0x30 bytes each | code |
| 175 | `view_overlay_clear(view,slot)` | ii | removes the layer | view; slot | code |

## Cameras

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 176 | `camera_set_fov(camera,degrees)` | if | opening angle | camera; degrees | tried |
| 177 | `camera_set_matrix(camera,matrix)` | ip | places the camera | camera; matrix | tried |
| 178 | `camera_new(out)` | p | makes a camera, 12 at most | out id 1..12 | tried |
| 179 | `camera_delete(camera)` | i | deletes it | camera | tried |

## Lights and effects

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 180 | `light_set_direction(light,x,y,z)` | ifff | direction of a sun or spot light | light id; vector | code |
| 181 | `light_set_colour(light,r,g,b)` | ifff | colour and strength | light id; colour | code |
| 182 | `light_new(out,type)` | pi | makes a light, 100 at most | out id; 0 sun, 1 point, 2 spot | code |
| 183 | `light_delete(light)` | i | deletes it | light id | code |
| 184 | `lights_load(out,file,glow)` | ppp | loads a light set (.lgh) and its glow pictures | out set id; .lgh file; glow.cfg or 0 | code |
| 185 | `lights_release(set)` | i | deletes a light set | set id | code |

## Text

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 186 | `font_load(out,file)` | pp | loads a .fnt font, shared by name | out id; file | code |
| 187 | `text_draw(font,x,y,size,colour,text,align)` | ifffipi | draws text on the window, 4:3 units kept in the middle of a wide window | as named; 0..1 places | code |
| 188 | `font_release(font)` | i | gives a font back | font | code |
| 189 | `text_draw_full(font,x,y,size,colour,text)` | ifffip | draws text, places 0..1 of the whole window | as named. Never sent by the game. | code |
| 190 | `text_width(out,font,size,text)` | pifp | measures text, letter pairs included | out width in the units of 187; font; size; text | code |

## Particles

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 191 | `particles_new(out,max)` | pi | makes a drawn cloud of points (messages.inc calls this group meshes) | out id; most points | tried |
| 192 | `particles_set(id,data,count)` | ipi | this frame's points | id; records of 0x24 bytes {pos3, rgba, velocity3, size, picture byte}; count | tried |
| 193 | `particles_set_texture(id,file,log2)` | ipi | picture of the points | id; image; log2 of the number of pictures in it, 0..8 | tried |
| 194 | `particles_set_stretch(id,scale)` | if | stretches points along their velocity | id; scale | code |
| 195 | `particles_delete(id)` | i | deletes it | id | tried |

## Skid marks

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 198 | `skid_new(out,max,file,length,box_min,box_max,cell,late)` | pipfppfi | makes a set of marks on the ground, 10 sets at most | out id; most marks; picture; metres per picture; box of the area vec3 or 0; vec3 or 0; smallest cell of the search tree; 1 = left out in some passes (+0x34) | code |
| 199 | `skid_delete(set)` | i | deletes it | set id | code |
| 200 | `skid_put(set,index,mark)` | iip | writes one mark, 0 = erases it | set; index; 0x58 bytes or 0 | code |
| 201 | `skid_put_all(set,count,marks)` | iip | erases all and writes a list | set; count; 0x58 bytes each | code |
| 202 | `skid_show(set,on)` | ii | shows or hides a set (+0x30). Never sent by the game | set; 0/1 | code |
| 203 | `skid_set_colour(set,colour)` | ii | one colour for all marks (+0x24,+0x28). Never sent by the game | set; rgba | code |

## 3D text

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 204 | `text3d_new(out,font,near,near_fade,far,far_fade)` | ppffff | makes a set of texts standing in the world | out set id; .fnt file; metres: hidden closer than near, fades in over near_fade, hidden beyond far (0 = never), fades out over far_fade | tried |
| 205 | `text3d_add(set,out)` | ip | adds one text | set; out number | tried |
| 206 | `text3d_set(set,item,pos,size,text,colour,back)` | iipfpii | place, size, words, colour of a text; it always faces the camera | set; item; vec3; height; text (99 characters fit); rgba, alpha 0 = hidden; colour of a filled box behind the text, alpha 0 = none | tried |
| 207 | `text3d_remove(set,item)` | ii | removes one text | set; item | code |
| 208 | `text3d_show(set,on)` | ii | shows or hides the set | set; 0/1 | tried |
| 209 | `text3d_delete(set)` | i | deletes the set | set | tried |

## Reflections

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 210 | `reflection_probe_new(out,size)` | pi | a live picture of the surroundings, for mirrors on objects (paint, helmet) | out id; size in pixels (the game's setting is at 0xe54018) | code |
| 211 | `reflection_probe_set_centre(probe,object)` | ii | object the picture is taken from (probe +4) | probe; object id | code |
| 212 | `reflection_probe_delete(probe)` | i | deletes it | probe | code |
| 213 | `object_use_probe(object,probe)` | ii | the object mirrors that picture (+0x2d0) | object id; probe or 0 | code |
| 214 | `cubemap_load(out,file)` | pp | loads a fixed surroundings picture | out id; .cfg with environment/right,left,top,bottom,front,rear. Never sent by the game | code |
| 215 | `cubemap_delete(cubemap)` | i | deletes it | id. Never sent by the game | code |
| 216 | `object_use_cubemap(object,cubemap)` | ii | the object mirrors that picture (+0x2d4) | object id; cubemap. Never sent by the game | code |

## Scene effects

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 217 | `track_set_wet_reflection(track,on,a,b,amount)` | iifff | mirror effect of the wet ground | track object id; 0/1; two values not made out; amount (track model +0x153c..0x1548) | code |

## Shadows

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 218 | `shadow_new(out,size)` | pi | a shadow for up to 20 objects (messages.inc calls this group particles) | out id; picture size | code |
| 219 | `shadow_add(shadow,object,file)` | iip | adds an object that throws this shadow, with its own shadow model | shadow; object id; model file | code |
| 220 | `shadow_add_part(shadow,object,file,part)` | iipp | the same with a named part of the file | shadow; object id; file; part | code |
| 221 | `shadow_hide(shadow,object,hidden)` | iii | leaves an object out | shadow; object id; 0/1. Never sent by the game | code |
| 222 | `shadow_delete(shadow)` | i | deletes it | shadow | code |
| 223 | `ambient_shadow_new(out,size)` | pi | as 218 for the soft shadow under objects | out id; size | code |
| 224 | `ambient_shadow_add(shadow,object,file)` | iip | as 219 | as 219 | code |
| 225 | `ambient_shadow_add_part(shadow,object,file,part)` | iipp | as 220 | as 220 | code |
| 226 | `ambient_shadow_delete(shadow)` | i | deletes it | shadow | code |
| 227 | `shadow_add_template(shadow,object,template)` | iii | as 219 with a loaded template (153) | shadow; object id; template | code |
| 228 | `ambient_shadow_add_template(shadow,object,template)` | iii | as 227 for the soft shadow | as 227 | code |

## 2D drawing

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 229 | `glow_new(out,count,file)` | pip | makes a set of flare pictures that face the camera | out id (100 at most); count; picture. Sent only by the engine itself for .lgh light sets. Only reached through 184 inside the engine; the game itself never sends it | code |
| 230 | `glow_set(set,data)` | ip | places the flares | set; 0x1c bytes each {pos3, direction3, size}. Only reached through 184 inside the engine; the game itself never sends it | code |
| 231 | `glow_delete(set)` | i | deletes the set | set. Only reached through 184 inside the engine; the game itself never sends it | code |
| 232 | `glow_set_hidden(set,hidden)` | ii | hides the set (+0x128) | set; 0/1. Never sent by the game | code |
| 233 | `sprite_load(out,file)` | pp | loads a 2D picture or a .frm list of pictures; shared by name | out id; file | tried |
| 234 | `sprite_load_skin(out,file,pnt)` | ppp | the same, with the pictures replaced from a .pnt skin | out id; file; .pnt file | code |
| 235 | `sprite_draw(sprite,left,top,right,bottom)` | iffff | draws it, places in 4:3 units kept in the middle of a wide window | sprite; 0..1 | tried |
| 236 | `sprite_draw_part(sprite,frame,left,top,right,bottom)` | iiffff | as 235 with a chosen picture (+0x140) | sprite; frame; 0..1 | code |
| 237 | `sprite_set_time(sprite,time)` | if | place in a moving sprite (+0x118), limited to 0..1 | sprite; time. Never sent by the game | code |
| 238 | `sprite_release(sprite)` | i | gives it back | sprite | tried |
| 239 | `quad_draw(points,colour)` | pi | filled shape with 4 corners | 4 corners of 3 floats {x,y,z} in 0..1; colour | code |
| 240 | `sprite_draw_quad(sprite,points,colour)` | ipi | picture on 4 free corners (turned, slanted) | sprite; 4 corners of 3 floats; colour | code |
| 241 | `rect_draw(left,top,right,bottom,colour)` | ffffi | filled rectangle in 4:3 units | 0..1; colour | tried |
| 242 | `frame_draw(left,top,right,bottom,colour)` | ffffi | outline of a rectangle in 4:3 units | 0..1; colour | code |
| 243 | `rect_draw_full(left,top,right,bottom,colour)` | ffffi | filled rectangle, 0..1 of the whole window | 0..1; colour. Never sent by the game | code |
| 244 | `line_draw(x1,y1,x2,y2,colour)` | ffffi | line in 4:3 units | 0..1; colour | tried |
| 245 | `line_draw_full(x1,y1,x2,y2,colour)` | ffffi | line, 0..1 of the whole window | 0..1; colour. Never sent by the game | code |
| 246 | `window_event_get(out sender,out event,out value,out text)` | pppp | inside a window callback: which control sent what. Not drawing at all: belongs to the menus | four outputs; read from 0xe4b364,0xe4b348,0xe4b340,0xe4b350; the game hands them on to its own callback table 0xe54048 (0xf18e0) | code |
| 247 | `menu_keys_set` | iiii | tells the menus which pad or keyboard buttons mean back, previous and next | back, 1, previous, next | code |

## Menus

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 248 | `ui_load` | pp | loads the main layout file with all dialogs, pointers and languages | file, language, input function | code |
| 249 | `ui_unload` |  | frees all menus, texts and pointers |  | code |
| 250 | `ui_ratio_get` | p | gives the width/height ratio the menus are laid out for | out float | code |
| 251 | `pointer_show` | i | shows or hides the mouse pointer | on | code |
| 252 | `ui_volume_set` | f | sets the loudness of menu sounds | volume 0-1 | code |
| 253 | `language_count` | p | gives the number of languages (.str files) found | out int | code |
| 254 | `language_name` | ip | gives the name of a language | index, out text | code |
| 255 | `language_current` | p | gives the index of the current language | out int | code |
| 256 | `language_set` | p | switches the language and reloads all texts | name | code |
| 257 | `text_get` | pp | gives the text of a key in the current language (1 = missing) | out text, key | code |
| 258 | `text_find` | pp | collects all text keys that begin with a prefix | prefix, out count | code |
| 259 | `text_key` | ip | gives one of the keys found by text_find | index, out key | code |
| 260 | `menu_open(out,name)` | pp | makes a menu from a dialog of the layout files | out menu, dialog name, callback | code |
| 261 | `menu_close(menu)` | i | removes a menu | menu | code |
| 262 | `menu_show` | iii | puts a menu on the screen | menu, flags (bit0 menus below inactive, bit1 menus below hidden), layer | code |
| 263 | `menu_hide` | i | takes a menu off the screen | menu | code |
| 264 | `element_draw_yourself` | i | lets the owner draw this element: event 0x13 comes when it is its turn | element | code |
| 265 | `element_rect` | ipppp | gives the place of an element, 0-1 of the screen | element, out left, out right, out top, out bottom | code |
| 266 | `menu_find(menu,id,out)` | ipp | gives an element by its name | menu, out element, name | code |
| 267 | `element_show` | i | shows an element | element | code |
| 268 | `element_hide` | i | hides an element | element | code |
| 269 | `element_enable` | ii | makes an element usable or greyed out | element, on | code |
| 270 | `picture_set` | ipp | puts another picture in a bitmap element | element, file, mask | code |
| 271 | `element_set_on` | ii | switches a button, tab, checkbox, radio or editbox on or off | element, on | code |
| 272 | `checkbox_get` | ip | tells whether a checkbox is on (not used by the game) | element, out int | code |
| 273 | `element_pressed` | ip | tells whether a button or picture is held down | element, out int | code |
| 274 | `menu_set_text(element,text)` | ip | sets the text of a button, spin, editbox or text element | element, text | code |
| 275 | `element_set_number` | ii | sets a number as the text of an element | element, number | code |
| 276 | `element_set_text_id` | ip | sets the text of an element by a key of the language file | element, key | code |
| 277 | `text_set_colour` | ii | sets the colour of a text element | element, colour | code |
| 278 | `editbox_get` | iip | gives what was typed in an editbox | element, capacity, out text | code |
| 279 | `editbox_limit` | ii | sets how many characters fit in an editbox | element, characters | code |
| 280 | `editbox_add_line` | ipi | adds a coloured line to a multi-line editbox | element, text, colour | code |
| 281 | `editbox_flag` | i | sets the number at +0x24 of the editbox data to 1; the chat uses it before opening its line, meaning unclear | element | guess |
| 282 | `list_rows` | ipp | gives the number of rows of a list | element, out int | code |
| 283 | `list_set_text` | iiip | sets the text of a cell; writing to the row after the last adds a row | element, row, column, text | code |
| 284 | `list_get_text` | iiiip | gives the text of a cell | element, row, column, capacity, out text | code |
| 285 | `list_set_row_value` | iii | keeps a number with a row | element, row, value | code |
| 286 | `list_get_row_value` | iip | gives the number kept with a row | element, row, out value | code |
| 287 | `list_set_cell_value` | iiii | keeps a number with a cell | element, row, column, value | code |
| 288 | `list_get_cell_value` | iiip | gives the number kept with a cell | element, row, column, out value | code |
| 289 | `list_set_cell_colour` | iiii | gives a cell its own colour (not used by the game) | element, row, column, colour | code |
| 290 | `list_set_cell_colour_number` | iiii | picks one of the three list colours for a cell | element, row, column, 0-2 | code |
| 291 | `list_set_cell_picture` | iiii | puts a sprite in a picture column | element, row, column, sprite | code |
| 292 | `list_select` | ii | selects a row (-1 none) | element, row | code |
| 293 | `list_get_selected` | ip | gives the selected row (-1 none) | element, out int | code |
| 294 | `list_remove_row` | ii | removes a row | element, row | code |
| 295 | `list_keep_rows` | ii | cuts the list to a number of rows (0 clears it) | element, count | code |
| 296 | `list_sort` | iiii | sorts the rows by a column | element, column, a, b | code |
| 297 | `list_flag` | i | sets the flag at +0xe0 of a list (not used by the game) | element, value | guess |
| 298 | `pull_add` | ip | adds a choice to a pull-down | element, text | code |
| 299 | `pull_select` | ip | selects a choice by its text | element, text | code |
| 300 | `pull_get` | ip | gives the text of the chosen one | element, out text | code |
| 301 | `pull_clear` | i | empties a pull-down | element | code |
| 302 | `pull_sort` | ii | sorts the choices of a pull-down | element, mode | code |
| 303 | `slider_set` | ii | sets the position of a slider | element, position | code |
| 304 | `slider_get` | ip | gives the position of a slider | element, out position | code |
| 305 | `slider_set_steps` | ii | sets the number of steps of a slider | element, steps | code |
| 306 | `slider_set_limits` | ip | limits how far a slider can go | element, two limits | code |
| 307 | `guide_show` | i | shows the help balloon of an element | element | code |
| 308 | `guide_hide` | i | hides the help balloon of an element | element | code |

## Track physics

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 309 | `track_load` | ippppppppiip | Loads the physics side of a track into a slot | track = 1 client copy, 2 in-process server copy (3 exists, unused); .trp/.trh file; .grv; .mrb; water file; .dfm; .lyt; objs.cfg; .roc; int 1 = client copy with pending grids; int light load (no deformation; also stops water changing over time); last pointer usually 0, meaning unknown. Handler 0x1ba450 | code |
| 310 | `track_flat` | ipp | Makes a slot an endless flat plane instead of a track | track = 1 client copy, 2 in-process server copy (3 exists, unused); float[4] plane. Never used by the game | code |
| 311 | `track_unload` | i | Frees the physics side of a track | track = 1 client copy, 2 in-process server copy (3 exists, unused) | code |
| 312 | `centreline_point(track,line,distance,offset,out)` | iiffp | World point at a distance and offset along a line (already in messages.inc) | track = 1 client copy, 2 in-process server copy (3 exists, unused); line 0-3; distance; offset; out: x, y, z first | tried |
| 313 | `centreline_locate(track,x,z,...)` | ifffpp | Nearest place on the centreline for a world point (already in messages.inc) | track = 1 client copy, 2 in-process server copy (3 exists, unused); x; z; height; out distance; out offset; answer 0 = found | tried |
| 314 | `ground_at` | ifffp | Ground under a spot: point, normal, surface number, zone number, ruts included | track = 1 client copy, 2 in-process server copy (3 exists, unused); x; z; height to start from (0x1f8520); out float[18]: 0-2 point, 3-5 normal, 6 surface, 7 zone, 8 is 1 on terrain; 9-11 and 15-17 stay unfilled. Never used by the game | tried |
| 315 | `centreline_length` | ip | Length of the centreline in metres | track = 1 client copy, 2 in-process server copy (3 exists, unused); out float | tried |
| 316 | `track_bounds` | ipp | Box around the whole track | track = 1 client copy, 2 in-process server copy (3 exists, unused); out float[3] min; out float[3] max | code |
| 317 | `groove_reset` | i | Puts groove back to none | track = 1 client copy, 2 in-process server copy (3 exists, unused) | code |
| 318 | `groove_pending` | iip | Pointer to the groove the client has added but not handed over | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer | code |
| 319 | `groove_current` | iip | Pointer to the groove grid in use | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer | code |
| 320 | `groove_set_block` | iipi | Overwrites one block of the groove | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; data laid out as the whole grid; block number | code |
| 321 | `groove_set_block_packed` | iipi | Overwrites one block of the groove from a packed block | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; packed data; block number | code |
| 322 | `groove_add_block` | iipi | Adds a packed block to the groove | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; packed data; block number | code |
| 323 | `groove_changes` | iipp | Bytes and changed-block flags for the picture; clears the changed marks | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out bytes; out flags. Handed to 142 | code |
| 324 | `groove_save` | ip | Saves groove to a file (header GRV) | track = 1 client copy, 2 in-process server copy (3 exists, unused); file name. Returns 0 on success | code |
| 325 | `groove_load` | ip | Loads groove from a file | track = 1 client copy, 2 in-process server copy (3 exists, unused); file name | code |
| 326 | `groove_multiplier` | if | How fast groove builds up | track = 1 client copy, 2 in-process server copy (3 exists, unused); float factor, stored at T+0x5d8 | code |
| 327 | `marbles_reset` | i | Puts loose material (marbles) back to none | track = 1 client copy, 2 in-process server copy (3 exists, unused) | code |
| 328 | `marbles_pending` | iip | Pointer to the marbles added but not handed over | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer | code |
| 329 | `marbles_current` | iip | Pointer to the marbles grid in use | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer | code |
| 330 | `marbles_set_block` | iipi | Overwrites one block of marbles | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; data laid out as the whole grid; block number | code |
| 331 | `marbles_set_block_packed` | iipi | Overwrites one block of marbles from packed data | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; packed data; block number | code |
| 332 | `marbles_add_block` | iipi | Adds a packed block of marbles | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; packed data; block number | code |
| 333 | `marbles_changes` | iipp | Bytes and changed-block flags of the marbles for the picture | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out bytes; out flags. Handed to 145 | code |
| 334 | `marbles_save` | ip | Saves marbles to a file (header MRB) | track = 1 client copy, 2 in-process server copy (3 exists, unused); file name | code |
| 335 | `marbles_load` | ip | Loads marbles from a file | track = 1 client copy, 2 in-process server copy (3 exists, unused); file name | code |
| 336 | `water_reset` | i | Puts water back to the state at load | track = 1 client copy, 2 in-process server copy (3 exists, unused) | tried |
| 337 | `water_set` | if | Sets the wetness of the whole track | track = 1 client copy, 2 in-process server copy (3 exists, unused); 0 dry .. 1 wet, as double | tried |
| 338 | `water_pending` | iip | Water change not handed over yet | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer to the global change (T+0x12c); out pointer to the grid (may be 0) | code |
| 339 | `water_current` | iipp | Wetness in use | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer to the global value (T+0x128, 0x7fffffff = 1.0); out pointer to the grid (may be 0) | code |
| 340 | `water_set_block` | iippi | Sets the global wetness and one block | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; pointer to the global value or 0; data laid out as the whole grid; block number | code |
| 341 | `water_set_block_packed` | iippi | Same from packed data | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; pointer to the global value or 0; packed data; block number | code |
| 342 | `water_add_block` | iippi | Adds to the global wetness and to one block, never below 0 | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; pointer to the global change or 0; packed data; block number | code |
| 343 | `water_changes` | iippp | Wetness 0..1 plus bytes and flags for the picture | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out pointer to float 0..1 (T+0x134); out bytes or 0; out flags. Handed to 143 | code |
| 344 | `water_save` | ip | Saves wetness to a file (header WET) | track = 1 client copy, 2 in-process server copy (3 exists, unused); file name | code |
| 345 | `water_multiplier` | if | How strongly wheels push water away | track = 1 client copy, 2 in-process server copy (3 exists, unused); float factor, stored at T+0x5dc | code |
| 346 | `line_info` | iippppppp | Segments of a line and its grid sizes | track = 1 client copy, 2 in-process server copy (3 exists, unused); line 0-3; out segment count; out pointer to exported segments of 0x1c bytes; out 5 grid numbers | code |
| 347 | `line_grid_size` | iipppp | Columns, rows and block size of a line grid | track = 1 client copy, 2 in-process server copy (3 exists, unused); line; out sizes | code |
| 348 | `terrain_size` | ippppp | Terrain columns, rows and block size | track = 1 client copy, 2 in-process server copy (3 exists, unused); out columns; out rows; out block width; out block height | code |
| 349 | `ruts_reset` | i | Removes all ruts | track = 1 client copy, 2 in-process server copy (3 exists, unused) | code |
| 350 | `ruts_pending` | ip | Pointer to the digging not handed over yet (client copy only) | track = 1 client copy, 2 in-process server copy (3 exists, unused); out pointer to int32 16.16 per point | code |
| 351 | `ruts_current` | ip | Pointer to the ruts in use | track = 1 client copy, 2 in-process server copy (3 exists, unused); out pointer to int32 16.16 per point | code |
| 352 | `ruts_set_block` | ipi | Overwrites one 64x64 block of ruts and lowers the ground there | track = 1 client copy, 2 in-process server copy (3 exists, unused); data laid out as the whole grid; block number. Used by 0x61130 | code |
| 353 | `ruts_add_block` | ipi | Adds a packed block of digging to the ruts and lowers the ground | track = 1 client copy, 2 in-process server copy (3 exists, unused); packed int32 block; block number. Used by 0x88df0 | code |
| 354 | `ruts_changes` | ipp | Shorts and changed-block flags for the drawn ground; clears the changed marks | track = 1 client copy, 2 in-process server copy (3 exists, unused); out shorts; out flags. Handed to 147 every frame | code |
| 355 | `ruts_save` | ip | Saves the ruts to a file (header DFM) | track = 1 client copy, 2 in-process server copy (3 exists, unused); file name. Returns 0 on success. Developer key writes temp.dfm (0xf5fc0) | code |
| 356 | `ruts_load` | ip | Loads ruts from a file; same columns and rows needed | track = 1 client copy, 2 in-process server copy (3 exists, unused); file name | code |
| 357 | `ruts_multiplier` | if | How deep wheels dig | track = 1 client copy, 2 in-process server copy (3 exists, unused); float factor, stored at T+0x7f8 | code |
| 359 | `track_extra_block` | ipp | Copies an unknown block of track data (empty on the live track, unused by the game) | track = 1 client copy, 2 in-process server copy (3 exists, unused); out buffer; source T+0x828, size T+0x820 | guess |
| 360 | `line_load` | ippii | Loads a line file (.tl) or makes an empty line | track = 1 client copy, 2 in-process server copy (3 exists, unused); out line id (1-100); file name; int 1 = make a line of zero offsets if the file is missing; int 1 = skip the curvature step. Handler 0x1ee080 | code |
| 361 | `line_offset_at` | ifp | Sideways offset of a line at a centreline distance | line id; distance; out float offset. Handler 0x1ec680 | code |
| 362 | `line_free` | i | Frees a loaded line | line id | code |
| 363 | `line_nearest` | iffpp | Nearest place on a line for a world point (function 0x1ed760 only skimmed) | line id; x; z; out segment; out values | guess |
| 364 | `line_next_segment` | iipp | Next segment of a line: type, length, signed radius, one more value | line id; segment; out next segment; out {type, length, radius, value at +0x5c}. Function 0x1edeb0 | code |
| 365 | `line_length` | ip | Length of the line itself | line id; out float. Handler 0x1ee030 | code |
| 366 | `line_point` | ifp | World point at a distance measured along the line itself | line id; distance; out float[3]. Function 0x1ec980 | code |
| 367 | `line_count` | ip | Number of points of a line | line id; out int. Handler 0x1ee390 | code |
| 368 | `line_points` | ipp | All points of a line in world space | line id; out float[3] per point; out int 1 = closed. Function 0x1ee3c0. The game uses it for the map | code |
| 369 | `weather_set` | ip | Gives physics its weather | track = 1 client copy, 2 in-process server copy (3 exists, unused); weather record of 0x18 bytes: conditions 0 clear 1 cloudy 2 rain, air temperature, ground temperature, air density, wind speed, wind direction in degrees | code |
| 370 | `shelters_get` | ipp | Places kept dry by a roof (.roc) | track = 1 client copy, 2 in-process server copy (3 exists, unused); out count; out 6 floats each: position, angle, size x, size z | code |
| 371 | `gate_boxes_create` | iip | Makes the solid boxes of the start gate, one per grid place | track = 1 client copy, 2 in-process server copy (3 exists, unused); count (max 50); 7 floats each: position, heading, size | code |
| 372 | `gate_boxes_enable` | ii | Makes the whole start gate solid or not | track = 1 client copy, 2 in-process server copy (3 exists, unused); 1 solid, 0 gone. Sent each frame from the gate state (0x106f50): 1 while it is above 0.1 | code |
| 373 | `pit_boxes_create` | iip | Makes the solid boxes of the pit stalls | track = 1 client copy, 2 in-process server copy (3 exists, unused); count (max 50); 7 floats each | code |
| 374 | `pit_boxes_enable` | ip | Makes single pit boxes solid or not (on for a stall whose rider is in the pits) | track = 1 client copy, 2 in-process server copy (3 exists, unused); int per box | code |
| 375 | `overjump_crash_off` | ii | Switches off the crash from landing too hard (event setting overjump_crash) | track = 1 client copy, 2 in-process server copy (3 exists, unused); 1 = no such crash. Stored at S+0x613c, read by the bike step 0x1a8560; 1 live | code |

## Particles

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 377 | `particle_system_new` | pp | makes a particle system from a definition (max number, life, size, colour and transparency keys) | out handle, definition ints | code |
| 378 | `particle_system_delete` | i | removes a particle system | handle | code |
| 379 | `particle_emitter_new` | ip | adds an emitter to a particle system | system, out emitter | code |
| 380 | `particle_emitter_delete` | ii | removes an emitter | system, emitter | code |
| 381 | `particle_emitter_place` | iippf | places an emitter and points it; no position = stop | system, emitter, position[3] or 0, direction[3], number | code |
| 382 | `particle_emitter_strength` | iiff | sets two numbers of an emitter, the second limited to 1 (probably rate and strength) | system, emitter, number, number | guess |
| 383 | `particle_emitter_velocity` | iipf | gives the emitter a speed that new particles inherit | system, emitter, velocity[3], number | code |
| 384 | `particle_read` | ippi | lists the living particles of a system: position, size, colour, frame | system, out count, out array of 0x24 bytes, max | code |

## Game cameras

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 387 | `screen_rain_load` | pppip | loads a glass surface (WSS file) with wipers for rain drops; never used by the game | out, WSS file, picture, number, wiper settings file or 0 | code |
| 388 | `screen_rain_update` | ippffp | moves the rain glass: matrix, speed and air values | handle, matrix, vector[3], number, number, vector[3] | guess |
| 389 | `screen_rain_clear` | i | removes all drops | handle | code |
| 390 | `screen_rain_draw` | ip | places the living drops in the world for drawing | handle, matrix | code |
| 391 | `screen_rain_hide` | i | draws no drops | handle | code |
| 392 | `screen_rain_delete` | i | removes the rain glass | handle | code |
| 393 | `camera_track_load` | pipif | loads the track side cameras | file, number of centreline points, points, closed, track length | code |
| 394 | `camera_compute` | iip | computes matrix, field of view and speed of one camera for one target; 0 = automatic track side camera | camera index, target, out 0x50 bytes | code |
| 395 | `camera_target_new` | ppp | makes something cameras can follow, with on-board and helmet cameras from files | out target, on-board file or 0, helmet file or 0 | code |
| 396 | `camera_target_delete` | i | removes a camera target | target | code |
| 397 | `camera_count` | ip | number of cameras a target can be seen with | target, out number | code |
| 398 | `camera_name` | iip | name of camera n | target, index, out text | code |
| 399 | `camera_target_update` | iipippppf | moves a camera target: place, chassis, steering, helmet, speed, track distance | target, active, position[3], surface, chassis matrix, steering matrix or 0, helmet matrix or 0, velocity[3], track distance | code |
| 400 | `camera_track_unload` |  | removes the track side cameras |  | code |
| 401 | `camera_onboard_load` | pp | loads a file of on-board cameras as template | out template, file | code |
| 402 | `camera_helmet_load` | pp | loads a file of helmet cameras as template | out template, file | code |
| 403 | `camera_target_new_from` | pii | makes a camera target from templates | out target, on-board template, helmet template | code |
| 404 | `camera_template_delete` | i | (the general `table_remove`) removes an on-board or helmet camera template | template | code |

## Other vehicles

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 405 | `remote_car_new(out,world,car,tyres,expected)` | pippp | Makes a car that follows given states: one body with collision shapes (0x1deb50) | out handle; world 1-3; car .cfg path; tyres .cfg path; id the file must have or 0 | code |
| 406 | `remote_car_set_state(id,state)` | ip | Gives a remote car its new place, speeds and wheels; hides it when the first int is 0 (0x1e0110) | remote car handle; state: int shown, matrix 16f at +4, speeds at +0x44, spin at +0x50, more vehicle and wheel values | code |
| 407 | `remote_car_get_state(id,out)` | ip | Reads back the current state (0x1e0a00) | remote car handle; out in the same layout | code |
| 408 | `remote_car_delete(id)` | i | Removes a remote car with body and shapes | remote car handle | code |
| 409 | `remote_car_setup_set(id,setup)` | ip | Applies a setup to a remote car | remote car handle; setup block 0x36c bytes | code |
| 410 | `remote_car_setup_get(id,setup)` | ip | Reads the setup of a remote car | remote car handle; out setup block | code |
| 418 | `contact_effects_read(world,out,count,max,reader)` | ippii | Fetches the running and finished touches with materials, speed, point and normal, for dust, sparks and sound (0x1bcc60) | world; out records of 0x3c bytes; out count; most records (game: 20); reader 0 or 1, each has its own memory: the game always sends 1, so 0 is free | code |
| 419 | `riders_ghost_set(world,on)` | ii | Bikes and remote bikes pass through each other or not (group +0x6140, 0x18c8e0, 0x165a50) | world; 0 = they hit each other (collide bits 0xf03), else not (0x303) | code |
| 420 | `contact_log_start(world,mode)` | ii | Switches the log of vehicle hits on, once; a second call changes nothing while it runs (0x1bce30) | world; mode 1 vehicles only, above 1 also vehicles with objects | code |
| 421 | `contact_log_reset(world,clock)` | ii | Empties the log and sets its clock (0x1bd160) | world; new clock in ms | code |
| 422 | `contact_log_next(world,cursor,out)` | ipp | Next finished hit of the log; returns 1 when there is none (0x1bd0a0) | world; in/out index, start with 0; out 7 values: type and handle of both, impact speed, start ms, ms since the start (types 1 object, 4 bike, 5 remote bike, 6 kart, 7 remote kart) | code |
| 423 | `contact_log_clear_finished(world)` | i | Resets the finished mark of all entries of the log (0x1bd1b0) | world | code |
| 424 | `car_new(out,world,car,tyres,expected,tyre_flag,callback)` | pipppii | Makes a fully simulated car (0x1de5f0, bodies in 0x1bf470) | out handle; world; car .cfg path; tyres .cfg path; id the file must have or 0; flag at car +0x22e48: 1 blocks renewing tyre wear; 1 = call the 10 ms callback for it | code |
| 425 | `car_delete(id)` | i | Removes a car with bodies, joints and shapes | car handle | code |
| 426 | `car_place(id,x,y,z,heading)` | iffff | Puts the car on the track, zeroes its inputs and switches its bodies on (0x1d55f0) | car handle; three place values and a heading (order of the four taken from the bike message 603) | code |
| 427 | `car_reset(id)` | iffff | Makes it ready to drive: full tank as in the setup, normal temperatures, whole engine, tyres of the setup (0x1d6700) | car handle | code |
| 428 | `pit_service_start(id,job)` | ip | Starts a pit stop: fuel, tyres, repair, worked off by the step (0x1d6c10, 0x1cec40) | car handle; job {fuel amount, tyre set, further values such as wing} | code |
| 429 | `pit_service_progress(id,active,done,total)` | ippp | How far the pit stop is | car handle; out active; out ms done; out ms total | code |
| 430 | `car_hold(id,on)` | ii | Pins the car where it stands, for a start grid | car handle; 0/1 | code |
| 431 | `car_take_off_track(id)` | i | Switches bodies and shapes off, keeps the car (0x1c3d90) | car handle | code |
| 432 | `car_setup_load(id,out,file)` | ipp | Reads a setup file into a setup block (0x1d8880) | car handle; out 0x36c bytes; path | code |
| 433 | `car_setup_save(id,setup,file)` | ipp | Writes a setup file (0x1d76d0) | car handle; setup block; path | code |
| 434 | `car_setup_set(id,setup)` | ip | Applies a setup (0x1d7ba0) | car handle; setup block | code |
| 435 | `car_setup_change(id,setup)` | ip | Applies a setup only when it differs and refreshes fuel, tyres and suspension (0x1d8200) | car handle; setup block | code |
| 436 | `car_setup_get(id,out)` | ip | Reads the setup in use (0x1d6ea0) | car handle; out 0x36c bytes | code |
| 437 | `car_info(id,setup,out)` | ipp | Ranges, names and numbers of steps for every setup value: what a garage screen needs (0x1d8cd0) | car handle; setup block; out block | code |
| 438 | `car_condition_get(id,out,set)` | ipi | Temperatures, engine state, fuel, and heat and wear of a tyre set (0x1d9be0) | car handle; out floats: [0],[1] temperatures, [2] engine state 0..1, [3] fuel, then tyres; tyre set from 1, 0 = the fitted one | code |
| 439 | `car_tyres_renew(id,set)` | ii | Clears heat and wear of one tyre set | car handle; tyre set from 1 | code |
| 440 | `car_tyre_wear_set(id,set,values)` | iip | Sets the three wear values of each tyre of a set (0x1da060) | car handle; tyre set from 1; 3 floats per tyre | code |
| 441 | `car_distance_reset(id)` | i | Sets the travelled distance (+0x3df88) to 0 | car handle | code |
| 442 | `car_steer(id,value)` | if | Steering | car handle; -1..1 | code |
| 443 | `car_rear_steer(id,direction)` | ii | Turns the rear axle, for cars with steer/rear/speed in the file | car handle; -1, 0, 1 | guess |
| 444 | `car_throttle(id,value)` | if | Gas | car handle; 0..1 | code |
| 445 | `car_brake(id,value)` | if | Foot brake | car handle; 0..1 | code |
| 446 | `car_clutch(id,value)` | if | Clutch | car handle; 0..1 | code |
| 447 | `car_handbrake(id,value)` | if | Hand brake | car handle; 0..1 | code |
| 448 | `car_gear_up(id)` | i | One gear up | car handle | code |
| 449 | `car_gear_down(id)` | i | One gear down | car handle | code |
| 450 | `car_gear_set(id,gear)` | ii | Wants a gear directly (H shifter) | car handle; gear number | code |
| 451 | `car_shift_allow(id,on)` | ii | With gearbox type 2 a shift is refused (+0x25060 = 1) in gears 0-2 while this is 0 (0x1c50b0) | car handle; 0/1 | guess |
| 452 | `car_brake_balance(id,value)` | if | Moves the brake balance while driving | car handle; 0..1 | code |
| 453 | `car_wing_move(id,direction)` | if | Moves the movable wing (file: Wing%d/Movable and MoveVelocity), for a wing that opens on straights (0x1da520) | car handle; speed factor, sign = direction | code |
| 454 | `car_pit_limiter_toggle(id,speed)` | if | Pit speed limiter on or off, only with ECU/PitLimiter in the file | car handle; speed in km/h | code |
| 455 | `car_starter(id,on)` | ii | Holds the starter button | car handle; 1 start, 0 released | code |
| 456 | `car_driver_gesture(id,part,gesture,value)` | iiif | Starts or ends a movement of the driver, same shape as the bike message 602 (0x1ddaf0, played by 0x1ce720) | car handle; part 0 arms, 2 head; gesture number, 0 ends; amount | code |
| 457 | `car_wiper(id,speed)` | ii | Chooses the wiper speed; the phase goes to the state at +0x1814 | car handle; 0 off, 1 on | guess |
| 458 | `car_state_get(id,out,reader)` | ipi | Everything needed to draw and hear the car (0x1da920) | car handle; out 0x2cec bytes; reader 0-1, each gets one-time events once, other values none | code |
| 459 | `car_wheel_positions(id,out,out2)` | ipp | Two values per axle side from the suspension geometry: the lowest points for ride height and balance (0x1dc420) | car handle; out floats; out floats | guess |
| 460 | `car_mass_and_balance(id,out x5)` | ippppp | Mass and its share per wheel, axle and side, with fuel, driver and ballast (0x1dc950) | car handle; five out pointers, any may be 0; only with all wheels on the ground | code |
| 461 | `car_average_new(id,slot,what,samples)` | iiii | Lets the engine average a value over the last steps, as a calm camera needs it (0x1ddca0) | car handle; slot 0-4; 0 direction, 3 acceleration (2 speed only for karts); number of steps | code |
| 462 | `car_file_tyres_id(file,out)` | pp | Reads which tyre id a car file wants | path; out text | code |
| 464 | `car_auto_gears(id,on)` | ii | Automatic gear changes (+0x3df9c) | car handle; 0/1 | code |
| 465 | `car_abs(id,on)` | ii | Helps against locked wheels (+0x3dfdc) | car handle; 0/1 | code |
| 466 | `car_traction_control(id,on)` | ii | Helps against spinning wheels (+0x3dfec) | car handle; 0/1 | code |
| 467 | `car_unused_aid(id,on)` | ii | Stored at +0x3dff0 and never read by any function: no effect | car handle; 0/1 | code |
| 468 | `car_auto_clutch(id,on)` | ii | Automatic clutch between AutoClutch/MinRPM and MaxRPM (+0x3df90) | car handle; 0/1 | code |
| 469 | `car_shift_help(id,on)` | ii | Lifts gas and works the clutch at gear changes (+0x3dfa0) | car handle; 0/1 | code |
| 470 | `car_fresh_tyres(id,on)` | ii | Tyres lose their wear at every reset and pit stop (+0x3dff4), unless the tyre flag of 424 is set | car handle; 0/1 | code |
| 471 | `car_data_new(out,car,tyres)` | ppp | Loads a car without a world, for a garage (0x1dea00) | out data handle; car .cfg; tyres .cfg | code |
| 472 | `car_data_setup_default(id,out)` | ip | Standard setup of loaded car data (0x1dd080) | data handle; out 0x36c bytes | code |
| 473 | `car_data_geometry(id,...)` | ippp | Matrices of the parts for a given setup, to draw the standing car (0x1dd500) | data handle; setup block; out block | code |
| 474 | `car_data_info(id,setup,out)` | ip | Like 437 for loaded data | data handle; setup block; out block | code |
| 475 | `car_data_delete(id)` | i | Frees loaded car data | data handle | code |
| 476 | `car_telemetry_start(id)` | i | Starts recording: 50,000 records of 0x197c bytes, 325 MB of memory | car handle | code |
| 477 | `car_telemetry_read(id,out,index)` | ipi | Reads one record | car handle; out 0x197c bytes; index, below 0 = latest | code |
| 478 | `car_telemetry_count(id,out)` | ip | Number of records | car handle; out count | code |
| 479 | `car_telemetry_save(id,file)` | ip | Writes the recording to a file | car handle; path | code |
| 480 | `kart_new(out,world,10 files,expected,tyre_flag,callback)` | pipppppppppppii | Makes a fully simulated kart (0x172a50, loader 0x171f00) | out handle; world; kart .cfg; rules .cfg or 0 (minimummass, tyre types); bodywork .cfg; chassis .cfg; engine .cfg; tyres .cfg; driver .cfg; front bumper .cfg; side pods .cfg; rear bumper .cfg; id the kart must have or 0; flag +0x37b70 as in 424; 1 = 10 ms callback | code |
| 481 | `kart_delete(id)` | i | Removes a kart | kart handle | code |
| 482 | `kart_place(id,x,y,z,heading)` | iffff | Puts the kart on the track, zeroes its inputs, clutch 1 (0x17e870) | kart handle; three place values and a heading (order from the bike message 603) | code |
| 483 | `kart_reset(id)` | iffff | Ready to drive: temperatures, fuel, tyres (0x17f7b0) | kart handle | code |
| 484 | `kart_hold(id,on)` | ii | Pins the kart where it stands | kart handle; 0/1 | code |
| 485 | `kart_take_off_track(id)` | i | Switches bodies and shapes off (0x1724e0) | kart handle | code |
| 486 | `kart_setup_load(id,out,file)` | ipp | Reads a setup file (0x17fe80); the standard setup when it fails | kart handle; out 0x2c4 bytes; path | code |
| 487 | `kart_setup_save(id,setup,file)` | ipp | Writes a setup file (0x1802c0) | kart handle; setup block; path | code |
| 488 | `kart_setup_set(id,setup)` | ip | Applies a setup and picks the least worn fitting tyre set | kart handle; setup block | code |
| 489 | `kart_setup_change(id,setup)` | ip | Applies a setup and refreshes fuel and tyres at once (0x180ab0) | kart handle; setup block | code |
| 490 | `kart_setup_get(id,out)` | ip | Reads the setup in use (0x17fc20) | kart handle; out 0x2c4 bytes | code |
| 491 | `kart_info(id,setup,out)` | ipp | Ranges, names and steps of the setup values (0x180f90) | kart handle; setup block; out block | code |
| 492 | `kart_condition_get(id,out,set)` | ipi | Fuel or battery charge, heat and wear of a tyre set (0x181d80) | kart handle; out floats; tyre set from 1, 0 = the fitted one | code |
| 493 | `kart_tyres_renew(id,set)` | ii | Clears heat and wear of a tyre set; refused when the tyre flag is set | kart handle; tyre set from 1 | code |
| 494 | `kart_tyre_wear_set(id,set,values)` | iip | Sets the wear values of a tyre set | kart handle; tyre set from 1; 3 floats per tyre | code |
| 495 | `kart_steer(id,value)` | if | Steering (+0x24dd4) | kart handle; -1..1 | code |
| 496 | `kart_throttle(id,value)` | if | Gas (+0x24dd8) | kart handle; 0..1 | code |
| 497 | `kart_brake(id,value)` | if | Brake pedal (+0x24ddc) | kart handle; 0..1 | code |
| 498 | `kart_hand_brake(id,value)` | if | Second brake (+0x24de0); with braking system 1 the driver takes a hand to the lever: the front brakes by hand | kart handle; 0..1 | code |
| 499 | `kart_clutch(id,value)` | if | Clutch (+0x24de4) | kart handle; 0..1 | code |
| 500 | `kart_gear_up(id)` | i | One gear up | kart handle | code |
| 501 | `kart_gear_down(id)` | i | One gear down | kart handle | code |
| 502 | `kart_gear_set(id,gear)` | ii | Wants a gear directly | kart handle; gear number | code |
| 503 | `kart_brake_balance(id,value)` | if | Brake balance while driving (+0x23a2c) | kart handle; 0..1 | code |
| 504 | `kart_radiator_set(id,value)` | if | Radiator cover, kept inside engine/RadiatorRange (+0x23d9c) | kart handle; value of the setup range | code |
| 505 | `kart_wing_move(id,direction)` | if | Moves the movable wing (Wing/Movable, MoveVelocity) | kart handle; speed factor, sign = direction | code |
| 506 | `kart_push(id,on,direction)` | iif | Somebody pushes the standing kart: force on the rear frame, only when slow and without gas (0x17b4a0) | kart handle; 0/1; forward or back, near 0 = straighten along the way it stands | code |
| 507 | `kart_push_start(id,on)` | ii | Pushes the kart forward to start its engine, ends above a speed; works only while +0x23de0 is set, probably the stalled engine | kart handle; 0/1 | code |
| 508 | `kart_starter(id,value)` | ii | Electric starter, when the engine file has one (0x174100) | kart handle; 1 start, -1 switch the engine off, 0 released | code |
| 509 | `kart_tuck(id,on)` | ii | Driver ducks for speed; meanwhile steering is limited and brake lever, clutch, gears and choke are blocked | kart handle; 0/1 | guess |
| 510 | `kart_choke_airbox(id,on)` | ii | Driver covers the air intake with a hand: richer and cooler mixture; needs airchoking in the kart file | kart handle; 0/1 | code |
| 511 | `kart_cover_radiator(id,on)` | ii | Driver covers the radiator with a hand; needs a radiator range | kart handle; 0/1 | code |
| 512 | `kart_driver_gesture(id,part,gesture,value)` | iiif | Starts or ends a movement of the driver, same shape as 602 (0x1853c0, played by 0x17a120) | kart handle; part 0 arms, 2 head; gesture number, 0 ends; amount | code |
| 513 | `kart_state_get(id,out,reader)` | ipi | Everything needed to draw and hear the kart (0x182bb0) | kart handle; out 0x1654 bytes; reader 0-2, each gets one-time events once | code |
| 514 | `kart_average_new(id,slot,what,samples)` | iiii | Average of a value over the last steps, result at +0x37f48 + 0x30*slot (0x185560, 0x17dba0) | kart handle; slot 0-4; 0 direction, 2 speed, 3 acceleration; number of steps | code |
| 515 | `kart_file_parts(kart,bodywork,out x7)` | ppppppppp | Reads which chassis, engine, tyres, driver and bodywork parts two files want | kart .cfg or 0; bodywork .cfg or 0; out texts chassis, engine, tyres, driver, front bumper, side pods, rear bumper | code |
| 520 | `kart_auto_gears(id,on)` | ii | Automatic gear changes (+0x37bb4, 0x1731a0) | kart handle; 0/1 | code |
| 521 | `kart_abs(id,on)` | ii | Helps against locked wheels above a speed (+0x37bb8) | kart handle; 0/1 | code |
| 522 | `kart_traction_control(id,on)` | ii | Helps against spinning wheels (+0x37bcc) | kart handle; 0/1 | code |
| 523 | `kart_unused_aid(id,on)` | ii | Stored at +0x37bd0 and never read: no effect | kart handle; 0/1 | code |
| 524 | `kart_auto_clutch(id,on)` | ii | Automatic clutch between AutoClutch/MinRPM and MaxRPM (+0x37b84) | kart handle; 0/1 | code |
| 525 | `kart_shift_help(id,on)` | ii | Lifts gas and works the clutch at gear changes (+0x37b90, 0x173290) | kart handle; 0/1 | code |
| 526 | `kart_auto_idle(id,on)` | ii | Gives a little gas at low rpm so the engine lives (+0x37b74, AutoIdle/*) | kart handle; 0/1 | code |
| 527 | `kart_fresh_tyres(id,on)` | ii | Tyres lose their wear at every reset (+0x37bd4) | kart handle; 0/1 | code |
| 528 | `kart_data_new(out,10 files)` | ppppppppppp | Loads a kart without a world, for a garage (0x184c80) | out data handle; kart .cfg; rules .cfg or 0 (minimummass, tyre types); bodywork .cfg; chassis .cfg; engine .cfg; tyres .cfg; driver .cfg; front bumper .cfg; side pods .cfg; rear bumper .cfg | code |
| 529 | `kart_data_setup_default(id,out)` | ip | Standard setup of loaded kart data | data handle; out setup block | code |
| 530 | `kart_data_geometry(id,out,out2,setup)` | ippp | Parts and wheels for a given setup, to draw the standing kart (0x185150) | data handle; two out blocks; setup block | code |
| 531 | `kart_data_info(id,out)` | ip | Like 491 for loaded data with its own setup | data handle; out block | code |
| 532 | `kart_data_delete(id)` | i | Frees loaded kart data | data handle | code |
| 533 | `remote_kart_new(out,world,10 files,expected)` | pippppppppppp | Makes a kart that follows given states (0x185c70) | out handle; world; kart .cfg; rules .cfg or 0 (minimummass, tyre types); bodywork .cfg; chassis .cfg; engine .cfg; tyres .cfg; driver .cfg; front bumper .cfg; side pods .cfg; rear bumper .cfg; id or 0 | code |
| 534 | `remote_kart_set_state(id,state)` | ip | New place, speeds and wheels of a remote kart; first int 0 hides it (0x187290) | remote kart handle; state: int shown, matrix 16f at +4, speed 3f at +0x44, 3f at +0x50, 3f at +0x5c, wheels after it | code |
| 535 | `remote_kart_get_state(id,out)` | ip | Reads back the current state | remote kart handle; out in the same layout | code |
| 536 | `remote_kart_delete(id)` | i | Removes a remote kart | remote kart handle | code |
| 537 | `remote_kart_setup_set(id,setup)` | ip | Applies a setup to a remote kart | remote kart handle; setup block | code |
| 538 | `remote_kart_setup_get(id,out)` | ip | Reads the setup of a remote kart | remote kart handle; out setup block | code |
| 540 | `kart_part_free(id)` | i | Frees what 539 loaded | part handle | code |
| 541 | `kart_rules_load(out,file)` | pp | Loads the rules of a class: least mass, tyre types and number of sets (0x1880b0) | out handle; path | code |
| 542 | `kart_rules_free(id)` | i | Frees them | handle | code |
| 544 | `kart_bodywork_free(id)` | i | Frees what 543 loaded | handle | code |
| 545 | `kart_chassis_load(out,file)` | pp | Loads a chassis file with its geom file (0x188370) | out handle; path | code |
| 546 | `kart_chassis_free(id)` | i | Frees it | handle | code |
| 547 | `kart_engine_load(out,file)` | pp | Loads an engine file with its curves (0x189150) | out handle; path | code |
| 548 | `kart_engine_free(id)` | i | Frees it | handle | code |
| 549 | `kart_tyres_load(out,file)` | pp | Loads a tyre file with all its tyres (0x189c50) | out handle; path | code |
| 550 | `kart_tyres_free(id)` | i | Frees it | handle | code |
| 551 | `kart_driver_load(out,file)` | pp | Loads a driver: id, mass, inertiabox (0x189f10) | out handle; path | code |
| 552 | `kart_driver_free(id)` | i | Frees it | handle | code |
| 553 | `kart_bumper_load(out,file,place)` | ppi | Loads a bumper or side pods with its geom and detachable parts (0x18a010) | out handle; path; 0 front, 1 sides, 2 rear | code |
| 554 | `kart_bumper_free(id)` | i | Frees it | handle | code |
| 555 | `kart_part_names(kart,bodywork,out x7)` | iippppppp | Like 515 from loaded parts | kart part; bodywork part; seven out texts | code |
| 556 | `kart_part_setup_load(kart,engine,out,file)` | iipp | Reads a setup file for loaded parts | kart part; engine part; out setup block; path | code |
| 557 | `kart_data_new_from_parts(out,10 parts)` | piiiiiiiiii | 528 from loaded parts (0x18c140) | out data handle; ten part handles in the order of 480 | code |
| 558 | `remote_kart_new_from_parts(out,world,10 parts,expected)` | piiiiiiiiiiip | 533 from loaded parts (0x18c2d0) | out handle; world; ten part handles; id or 0 | code |
| 563 | `kart_telemetry_start(id)` | i | Starts recording: 50,000 records of 0x1034 bytes, 207 MB of memory | kart handle | code |
| 564 | `kart_telemetry_read(id,out,index)` | ipi | Reads one record | kart handle; out 0x1034 bytes; index, below 0 = latest | code |
| 565 | `kart_telemetry_count(id,out)` | ip | Number of records | kart handle; out count | code |
| 566 | `kart_telemetry_save(id,file)` |  | Writes the recording to a file; the handler was not in the list, name taken from the place after 565 as with cars | kart handle; path | guess |

## Bike

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 567 | `bike_new(out,session,cfg,rules,tyres,id,rider,keep_tyres,soft,callback)` | pipppppiii | Loads a bike with all its physics parts and puts it, switched off, into a session; several bikes can exist side by side | out handle; session 1-3; path of the bike cfg (bikes\x\x.cfg); the cfg of the race series, or 0 for none; path of the tyres (tyres\x\x.cfg); wanted bike id or 0; rider cfg path; 1 keeps tyre state so it is not renewed at spawn (+0x23250); 1 allows soft ground (+0x268); 1 calls the telemetry callback for this bike (+0x48) | tried |
| 568 | `bike_set_number(bike,n)` | ii | Stores a free number in the bike (+0x10) that marks it in the collision list; never sent by the game | bike handle; number | code |
| 569 | `bike_free(bike)` | i | Destroys a bike and its bodies; never sent by the game (it frees the whole session instead) | bike handle | tried |
| 570 | `bike_take_off(bike)` | i | Switches the bike off: bodies and shapes disabled, it leaves the track but stays loaded | bike handle | tried |
| 571 | `setup_load(bike,out,file)` | ipp | Fills a setup from a setup file, or with the default setup when the name is empty | bike handle; out setup, 0x2cc bytes, layout in bike.md; file path or "" | code |
| 572 | `setup_save(bike,setup,file)` | ipp | Writes a setup file (magic 0x459353c8, version 0x116, bike id, setup version, values) | bike handle; setup; file path | code |
| 573 | `setup_fits(bike,file)` | ip | Tells if a setup file belongs to this bike and setup version | bike handle; file path; answer 0 = fits, 1 = no | code |
| 574 | `setup_apply(bike,setup)` | ip | Stores all setup choices in the bike; most take effect at the next spawn (603-605) | bike handle; setup | code |
| 575 | `setup_get(bike,out)` | ip | Reads the setup choices now stored in the bike | bike handle; out setup | tried |
| 576 | `setup_apply_live(bike,setup)` | ip | Applies a setup without a spawn: rake, offsets, springs, preload, oil, ride height, dampers, pivot, length. Never sent by the game. Does nothing when only dampers, gears, brakes or electronics differ, and does not recalculate gear ratios, final ratio or brake pressure | bike handle; setup | tried |
| 577 | `bike_info(bike,setup,out)` | ipp | All ranges and choices of the bike for the garage screen: steps, springs, gears, sprockets, tyre names, sets, brakes, maps, rpm limits, rider type | bike handle; setup or 0 for the tyre choice; out, about 0x4e84 bytes, layout in 0x19a850 | code |
| 578 | `bike_status(bike,out,front_set,rear_set)` | ipii | Engine and water temperature, thermostat, fuel, tyre surface temperature, wear, pressure, mud, ECU choices, dirt on the bike | bike handle; out 0x88 bytes; tyre set to report per wheel, 0 = in use, else number + 1 | code |
| 579 | `tyres_new(bike,front_set,rear_set)` | iii | Makes the wear and dirt of a tyre set new; refused when the bike was made with keep_tyres | bike handle; set + 1 per wheel, 0 = leave | code |
| 580 | `tyres_set_wear(bike,front_set,front_wear,rear_set,rear_wear)` | iipip | Writes the wear of the three tread zones of a tyre set, used to bring a tyre back | bike handle; set + 1; pointer to 3 values; set + 1; pointer to 3 values | code |
| 581 | `bike_clean(bike)` | i | Removes the mud from the bike (+0x24a28) | bike handle | code |
| 582 | `input_lean(bike,v)` | if | Steer or lean input for the next step | bike handle; -1..1 | code |
| 583 | `input_throttle(bike,v)` | if | Throttle input | bike handle; 0..1 | tried |
| 584 | `input_front_brake(bike,v)` | if | Front brake input | bike handle; 0..1 | code |
| 585 | `input_clutch(bike,v)` | if | Clutch input | bike handle; 0..1, 1 = pulled | tried |
| 586 | `input_shift_up(bike)` | i | Asks for one gear up | bike handle | tried |
| 587 | `input_shift_down(bike)` | i | Asks for one gear down | bike handle | code |
| 588 | `input_shifter(bike,dir)` | ii | Shift pedal that is held, for the preload shifter | bike handle; -1, 0 or 1 | code |
| 589 | `input_neutral_lock(bike,on)` | ii | Neutral lock lever of road gearboxes; never sent by the game | bike handle; 0 or 1 | code |
| 590 | `input_rear_brake(bike,v)` | if | Rear brake input | bike handle; 0..1 | code |
| 591 | `input_rider_side(bike,v)` | if | Rider leans left or right | bike handle; -1..1 | code |
| 592 | `input_rider_forward(bike,v)` | if | Rider leans forward or back | bike handle; -1..1 | code |
| 593 | `input_foot_out(bike)` | i | Puts a foot out (dab); send every frame while held | bike handle | code |
| 594 | `input_stand(bike,on)` | ii | Rider stands (1) or sits (0); stored at +0x2bc | bike handle; 0 or 1 | code |
| 595 | `input_low_speed(bike,on,v)` | iif | Walks the bike forward or back with the feet | bike handle; on; speed and direction -1..1 | code |
| 596 | `pit_limiter(bike,kmh)` | if | Switches the pit speed limiter on or off if the bike has one and is slow enough; never sent by the game | bike handle; limit in km/h | code |
| 597 | `launch_control(bike)` | i | Switches launch control on or off if the bike has one; never sent by the game | bike handle | code |
| 598 | `engine_map(bike,n)` | ii | Selects an engine map at once, also while riding; never sent by the game | bike handle; map number from 0 | code |
| 599 | `ecu_next_page(bike)` | i | Next page of the ECU: map, traction control, engine braking, anti wheelie; needs a bike with an ECU; never sent by the game | bike handle | code |
| 600 | `ecu_change(bike,step)` | ii | Raises or lowers the value on the ECU page; never sent by the game | bike handle; -1 or 1 | code |
| 601 | `input_starter(bike,on)` | ii | Starter button or kick starter | bike handle; 0 or 1 | tried |
| 602 | `rider_gesture(bike,kind,which,v)` | iiif | Makes the rider celebrate, complain, raise an arm, do a trick or turn the head; send every frame | bike handle; kind 0 gesture, 1 raised arm, 2 head; which: gesture 0 stops, 1 look back, 2 complaint, 3 celebration, 4 frustration, 5 tear-off, 6-15 tricks, 16 wheelie, 17 leg dangle (not the id in the pose), arm 0/1, head 1 or 2 for the side, 0 straight; head turn 0..1 | tried |
| 603 | `bike_place(bike,x,z,heading,y)` | iffff | Puts the bike on the ground with speed zero and a fresh state but keeps fuel, tyres and temperatures; the game uses it for every reset | bike handle; x; z; heading in degrees; height to look down from | tried |
| 604 | `bike_spawn(bike,x,z,heading,y)` | iffff | Full start: fuel, temperatures, damage, engine and ECU renewed, then 603 | bike handle; x; z; heading in degrees; height to look down from. The frame's body (+0x440) ends up 0.92 m behind x, z (measured with one bike) | tried |
| 605 | `bike_spawn_held(bike,x,z,heading,y,static)` | iffffi | As 604, but springs hold the bike upright with the engine off: the garage uses it to measure sag | bike handle; x; z; heading in degrees; height; 0 with rider, 1 without rider | code |
| 606 | `bike_state(bike,out,reader)` | ipi | Complete live state for views, sound and plugins: 0x760 bytes with every part matrix, wheels, suspension, engine, rider, geometry and even suspension frequency and damping ratio | bike handle; out; reader 0-2 has its own averages and shift events, -1 none | tried |
| 607 | `bike_average(bike,slot,kind,ms)` | iiii | Keeps a running average of a vector in the bike, delivered in 606 | bike handle; slot 0-4; kind 0 heading, 1 ground normal, 2 velocity, 3 g-forces; length in ms | code |
| 608 | `cfg_ids(file,out_tyres,out_rider)` | ppp | Reads tyres/id and rider/id from a bike cfg | file path; out text or 0; out text or 0 | code |
| 613 | `set_air_steer_reverse(bike,on)` | ii | Steering direction in the air (option sim/air_steer_reverse) | bike handle; 1 = inverted | code |
| 614 | `set_auto_shift(bike,on)` | ii | Automatic gear changes (aids/autoshift) | bike handle; 0 or 1 | code |
| 615 | `set_brake_help(bike,on)` | ii | Brake help (aids/brakehelp) | bike handle; 0 or 1 | code |
| 616 | `set_traction_help(bike,on)` | ii | Traction help (aids/tractionhelp) | bike handle; 0 or 1 | code |
| 617 | `set_wheelie_help(bike,on)` | ii | Wheelie help with the WheelingHelp settings; still works in the step but the game never sends it | bike handle; 0 or 1 | code |
| 618 | `set_lean_curve(bike,on)` | ii | Uses another response curve for the fore and aft lean input (+0x244c8); never sent by the game | bike handle; 0 or 1 | code |
| 619 | `set_auto_lean(bike,bits)` | ii | Rider leans by itself (aids/autoriderlrlean, autoriderfblean, sim/air_riderlrlean) | bike handle; 1 sideways, 2 fore and aft, 4 the lean stick also moves the rider in the air | code |
| 620 | `set_auto_foot(bike,on)` | ii | Foot out by itself (aids/autoriderdab) | bike handle; 0 or 1 | code |
| 621 | `set_auto_sit(bike,on)` | ii | Sits down by itself in corners (aids/autoridersit) | bike handle; 0 or 1 | code |
| 622 | `set_lean_help(bike,bits,smooth)` | iif | Lean help (aids/leanhelp, leanhelp_scale) | bike handle; 1 smooth lean, 2 direct lean; smoothing | seen |
| 623 | `set_stability_help(bike,on,strength)` | iif | Stability help (aids/stabilityhelp, stabilityhelp_scale): adds balance torque | bike handle; 0 or 1; strength 0..1 | seen |
| 624 | `set_auto_clutch(bike,on)` | ii | Automatic clutch (aids/autoclutch) | bike handle; 0 or 1 | seen |
| 625 | `set_shift_help(bike,on)` | ii | Cuts and blips the throttle while shifting (aids/shifthelp) | bike handle; 0 or 1 | seen |
| 626 | `set_fresh_tyres(bike,on)` | ii | New tyres at every spawn (aids/autotyreschange) | bike handle; 0 or 1 | seen |
| 627 | `set_direct_steer(bike,mode)` | ii | Direct steering without the balance model (hardcore/directsteer) | bike handle; 0 off, 1 torque, 2 angle, 3 angle forced | seen |
| 628 | `input_steer_torque(bike,nm)` | if | Torque on the bars in direct steer mode 1 | bike handle; torque | code |
| 629 | `input_steer_angle(bike,deg)` | if | Wanted bar angle in direct steer modes 2 and 3 | bike handle; angle in degrees | code |
| 630 | `bikedesc_new(out,cfg,rules,tyres)` | pppp | Loads a bike description without physics (for menus and other riders) | out handle; same paths as 567 | code |
| 631 | `bikedesc_setup(desc,out)` | ip | Default setup of a description | description; out setup | code |
| 632 | `bikedesc_springs(desc,setup,out_front,out_rear)` | ippp | Suspension travel of a described bike for a setup | description; setup; out front fraction; out rear fraction | code |
| 633 | `bikedesc_pose(desc,setup,pose,out)` | ippp | Matrices of all parts of a described bike for a setup and pose, without physics | description; setup; pose (matrix, steer, fork, wheel angles, shock); out matrices | code |
| 634 | `bikedesc_info(desc,out)` | ip | Info block of a description, as 577 | description; out | code |
| 635 | `bikedesc_free(desc)` | i | Frees a description | description | code |
| 636 | `ride_corner_speed(bike,out,radius,bank)` | ipff | Speed the bike can hold in a corner, from its own grip and downforce; part of a computer rider the game does not use | bike handle; out m/s; radius in m; banking in degrees | code |
| 637 | `ride_pedals_for(bike,out,speed,accel)` | ipff | Throttle (0..1) or brake (-1..0) needed for a wanted acceleration at a speed; unused computer rider part | bike handle; out -1..1; speed m/s; wanted acceleration | code |
| 638 | `ride_brake_speed(bike,out,speed,distance)` | ipff | Highest speed now to be at a given speed after a distance; unused computer rider part | bike handle; out m/s; speed at the end; distance in m | code |
| 639 | `fork_force(bike,travel,out_total,out_spring)` | ifpp | Fork force at a travel, for the suspension graph | bike handle; travel in m; out total; out spring | code |
| 640 | `fork_damping(bike,speed,out)` | ifp | Fork damper force at a speed, for the damper graph | bike handle; speed in m/s; out force | code |
| 641 | `shock_damping(bike,speed,out)` | ifp | Shock damper force at a speed | bike handle; speed in m/s; out force | code |
| 642 | `steer_damping(bike,speed,out)` | ifp | Steering damper torque at a turning speed; never sent by the game | bike handle; degrees per second; out torque | code |
| 643 | `ghost_new(out,session,cfg,rules,tyres,rider,id)` | pippppp | Makes a bike without own physics that is pulled along by springs to the pose it is given; used for the other riders and for replays | out handle; session (1 ride, 2 replay); paths as 567; rider cfg; wanted bike id or 0 | tried |
| 644 | `ghost_set(ghost,state)` | ip | Gives a ghost its next pose | ghost handle; state: +0 shown, +4 spawn counter, +8 matrix, +0x48 velocity, +0x54 acceleration, +0x60 turning speed, +0x6c fork and +0x70 shock (`fork_travel[2]`, `shock_travel[2]` of `rider_pose`; 0 = pushed in all the way, and the bike then sinks), +0x74 and +0x78 wheel angles, +0x84 steer (`steer`), +0x88 rider fallen (`fallen`) | tried |
| 645 | `ghost_get(ghost,out)` | ip | Reads the smoothed pose, wheel contacts and surfaces of a ghost | ghost handle; out about 0xec bytes | tried |
| 646 | `ghost_free(ghost)` | i | Removes a ghost | ghost handle | tried |
| 647 | `ghost_setup(ghost,setup)` | ip | Setup of a ghost (geometry, springs, tyres) | ghost handle; setup | code |
| 648 | `ghost_get_setup(ghost,out)` | ip | Reads the setup of a ghost | ghost handle; out setup | code |
| 650 | `ghost_no_contact(ghost,on)` | ii | Switches the collisions of one ghost off or on | ghost handle; 1 = nothing touches it | code |
| 652 | `bikecfg_free(cfg)` | i | Frees a loaded bike cfg | cfg handle | code |
| 653 | `tyrelist_load(out,file)` | pp | Loads the tyre list of a cfg: id, refname, name, number of sets for each wheel, tyre setting | out handle; file path | code |
| 654 | `tyrelist_free(list)` | i | Frees a tyre list | list handle | code |
| 655 | `tyredata_load(out,file)` | pp | Loads the complete tyre data (up to 10 per wheel, 0x1330 bytes each) | out handle; file path | code |
| 656 | `tyredata_free(data)` | i | Frees tyre data | data handle | code |
| 657 | `ridercfg_load(out,file)` | pp | Loads the rider weight from a rider cfg | out handle; file path | code |
| 658 | `ridercfg_free(rider)` | i | Frees a loaded rider cfg | rider handle | code |
| 659 | `bikecfg_ids(cfg,out_tyres,out_rider)` | ipp | As 608, from a loaded bike cfg | cfg handle; out text or 0; out text or 0 | code |
| 660 | `bikedesc_from(out,cfg,rules,tyres)` | piii | As 630, from loaded cfgs instead of files | out handle; cfg handle; handle of the series; handle of the tyres | code |
| 661 | `ghost_from(out,session,cfg,rules,tyres,rider,id)` | piiiiip | As 643, from loaded cfgs instead of files | out handle; session; cfg handle; handle of the series; handle of the tyres; rider handle; wanted bike id or 0 | code |

## Sound

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 665 | `recorder_start(bike)` | i | Outside 567-664: starts the built-in physics recorder of a bike, 50000 steps (100 s), takes 233 MB; never sent by the game | bike handle | code |
| 666 | `recorder_get(bike,out,n)` | ipi | Outside 567-664: one recorded step, 0x1234 bytes | bike handle; out; step from 0 (oldest) on | code |
| 667 | `recorder_count(bike,out)` | ip | Outside 567-664: number of recorded steps | bike handle; out | code |
| 668 | `recorder_save(bike,file)` | ip | Outside 567-664: writes the recording to a file: count, then 0x1234 bytes per step | bike handle; file path | code |
| 669 | `sound_master_volume` | f | Sets the volume of everything. | volume 0..1 (float) | code |
| 670 | `sound_open` | iii | Opens the sound device. | driver index; max sounds; EFX on (mxbikes.ini [sound]) | code |
| 671 | `sound_play` | i | Starts a source. | source id | tried |
| 672 | `sound_volume` | if | Sets a source's volume. | source id; volume (float) | tried |
| 673 | `sound_loop` | ii | Loops a source or not. | source id; on | code |
| 674 | `sound_min_distance` | if | Sets the distance where a source starts to get quieter. | source id; metres (float) | code |
| 675 | `sound_rolloff` | if | Sets how fast a source gets quieter with distance. | source id; factor (float) | code |
| 676 | `sound_set_buffer` | ii | Gives a source its sample and stops the source. | source id; buffer id | tried |
| 677 | `sound_pitch` | if | Sets a source's pitch. | source id; factor, 1 = as recorded (float) | code |
| 678 | `sound_position` | ifff | Sets a source's place in the world. | source id; x; y; z (floats) | tried |
| 679 | `sound_velocity` | ifff | Sets a source's speed, for doppler. | source id; x; y; z (floats) | code |
| 680 | `sound_is_playing` | i | Tells whether a source plays. | source id; the result is the return value | tried |
| 681 | `sound_stop` | i | Stops a source. | source id | code |
| 682 | `sound_sources_new` | ip | Makes sources. | count; out: ids | tried |
| 683 | `sound_sources_delete` | ip | Deletes sources. | count; ids | tried |
| 684 | `sound_buffers_new` | ip | Makes empty buffers. | count; out: ids | tried |
| 685 | `sound_buffers_delete` | ip | Deletes buffers. | count; ids | tried |
| 686 | `sound_buffer_load` | pii | Loads a .wav file (PCM) into a buffer. | file path; buffer id; flags (bit 1 = no position, bit 2 = play at once on the quietest channel, no reverb) | tried |
| 687 | `sound_wav_load` | pp | Loads a .wav file into memory only. | file path; out: wav id | code |
| 688 | `sound_wav_free` | i | Frees a loaded wav. | wav id | code |
| 689 | `sound_buffer_from_wav` | iii | Fills a buffer from a loaded wav. | wav id; buffer id; flags as in 686 | code |
| 690 | `listener_position` | fff | Places the ear. | x; y; z (floats) | code |
| 691 | `listener_orientation` | ffffff | Turns the ear. | forward x, y, z; up x, y, z (floats) | code |
| 692 | `listener_velocity` | fff | Sets the ear's speed, for doppler. | x; y; z (floats) | code |
| 693 | `soundset_load` | ppp | Loads a .ssc set: a list of looped sounds with places. | out: set id; .ssc path; folder for names that start with * | code |
| 694 | `soundset_free` | i | Frees a set. | set id | code |
| 695 | `soundset_play` | i | Starts every source of a set. | set id | code |
| 696 | `soundset_stop` | i | Stops every source of a set. | set id | code |
| 697 | `reverb_load` | p | Loads a .env file: reverb environments and the boxes where they count. | file path | code |
| 698 | `reverb_unload` |  | Removes the reverb environments and boxes. | none | code |

## Video

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 699 | `video_open` | pp | Opens an Ogg file with Theora picture and/or Vorbis sound. | out: video id; file path | code |
| 700 | `video_play` | i | Plays it. | video id | code |
| 701 | `video_pause` | i | Pauses it. Not used by the game. | video id | code |
| 702 | `video_volume` | if | Volume of its sound. | video id; volume (float) | code |
| 703 | `video_is_playing` | i | Tells whether it still plays. | video id; the result is the return value | code |
| 704 | `video_close` | i | Closes it. | video id | code |

## Controllers

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 705 | `dli_load` | p | Loads every .dli input plugin of a folder. | folder ("plugins") | code |
| 706 | `input_freeze` | i | Stops the game's controls: only temporary controls and controls made with the last flag still update. Mouse steering and head tracking stop too. | on | code |
| 707 | `calibration_finish` |  | Takes the axes' present place as centre and ends the calibration steps. | none | code |
| 708 | `device_name` | ip | Name of a DirectInput device. | device index; out: text | code |
| 709 | `device_axis_count` | ip | Number of axes of a DirectInput device. | device index; out int | code |
| 710 | `device_axis_name` | iip | Name of an axis. | device index; axis; out: text | code |
| 711 | `device_axis_raw` | iip | Raw value of an axis. | device index; axis; out int | code |
| 712 | `calibration_range` | iipp | Lowest and highest value of an axis so far. | device index; axis; out min; out max | code |
| 713 | `calibration_start` |  | Sets lowest and highest of every axis to the present value. | none | code |
| 714 | `calibration_step` |  | Widens the ranges with the present values. Sent every frame while calibrating. | none | code |
| 715 | `calibration_begin_edit` |  | Lets the axes use a copy of the ranges that may be edited. | none | code |
| 716 | `calibration_cancel` |  | Goes back to the saved ranges. | none | code |
| 717 | `calibration_apply` |  | Makes the edited ranges the saved ones. | none | code |
| 718 | `device_count` | p | Number of DirectInput devices. | out int | code |
| 719 | `calibration_save` | p | Writes the ranges to a file. | file path (profiles\X\calib.txt) | code |
| 720 | `calibration_load` | p | Reads the ranges from a file. | file path | code |
| 721 | `key_pressed(scancode)` | i | Tells whether a key went down this frame. | DirectInput scancode; the result is the return value | code |
| 722 | `key_down(scancode)` | i | Tells whether a key is held. | DirectInput scancode; the result is the return value | code |
| 723 | `mouse_steering` | ppp | Reads the mouse as a stick. | out x; out y (floats); out int[3] buttons, or null | code |
| 724 | `mouse_sensitivity` | i | Sets the mouse stick's speed. | percent (int, default 80) | code |
| 725 | `mouse_deadzone` | f | Sets the mouse stick's dead zone. | 0..1 (float) | code |
| 726 | `mouse_linearity` | f | Sets the mouse stick's curve. | float | code |
| 727 | `mouse_smooth` | f | Sets the mouse stick's smoothing. | float | code |
| 728 | `mouse_steering_stop` | i | Stops (1) or restarts (0) the mouse stick. | 1 = stopped | code |
| 729 | `mouse_centre` |  | Puts the mouse stick back in the middle. | none | code |
| 730 | `mouse_movement` | pp | Mouse movement of this frame. | out dx; out dy | code |
| 731 | `pointer_idle` | p | Tells whether the pointer was still. | out int | code |
| 732 | `input_idle_time` | p | Milliseconds without any input. | out int | code |
| 733 | `freetrack_pose` | pp | Head pose from Freetrack, as the program gives it. | out float[3] angles; out float[3] position | code |
| 734 | `kinect_pose` | pp | Three angles from kinect.dll, turned from degrees into radians. | out float[3] angles; out float[3], always zero | code |
| 735 | `trackir_pose` | pp | Head pose from TrackIR (NPClient64.dll), as fractions of a half turn in radians. | out float[3] angles; out float[3] position | code |

## Input mapping

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 736 | `vr_head_pose` | pp | Head pose from the VR headset; returns 1 without one. | out float[3] angles; out float[3] position (metres is a guess) | code |
| 737 | `vr_recentre` |  | Makes the present head pose the middle. | none | code |
| 738 | `vr_freeze_pose` | i | Keeps the last VR head pose while on. | on | code |
| 739 | `control_new` | ppii | Makes a named control. | out: control id; name; kind (1 one way, 2 two ways, 3 once per press, 4 while held); 1 = also works while input is frozen | seen |
| 740 | `control_new_temp` | p | Makes a control without a name, for editing. | out: control id | code |
| 741 | `control_delete` | i | Deletes a control. | control id | code |
| 742 | `control_value(control,out)` | ip | Value after dead zone, smoothing, curve and gain. | control id; out float | code |
| 743 | `control_value_linear` | ip | Value before smoothing, curve and gain. | control id; out float | code |
| 744 | `forcefeedback_create` | ii | Makes the constant force effect on the control's device. | control id; 1 = two axes | code |
| 745 | `forcefeedback_destroy` | i | Removes the effect. | control id | code |
| 746 | `forcefeedback_start` | i | Starts the effect. | control id | code |
| 747 | `forcefeedback_stop` | i | Stops the effect. | control id | code |
| 748 | `forcefeedback_set` | ip | Sets the wanted force. The game sends it every frame while riding. | control id; float[2] | code |
| 749 | `control_has_forcefeedback` | iip | Tells whether the control's device can do force feedback. | control id; 0 (meaning unknown); out int | code |
| 750 | `control_listen_start` | i | Remembers the state of all devices, to wait for a new binding. | control id | code |
| 751 | `control_listen_poll` | ip | Looks for a moved axis or pressed button and binds it. Returns 0 = bound, 1 = nothing yet, 2 = first of two keys bound. | control id; byte[256] by scancode: not 0 = ignore this key | code |
| 752 | `control_binding_get` | ip | Reads a binding, with readable device and input names. | control id; out: 0xb8 bytes, layout in the .md | code |
| 753 | `control_binding_set` | ip | Writes a binding. | control id; same 0xb8 bytes | code |
| 754 | `control_same_input` | ii | Compares the bindings of two controls; returns 0 when they share an input. | control id; control id | code |
| 755 | `controls_load` | p | Reads all bindings from a file. | file path (profiles\X\controls.txt) | code |
| 756 | `controls_save` | p | Writes all bindings to a file. | file path | code |
| 757 | `control_copy` | ii | Copies binding and settings. | to: control id; from: control id | code |
| 758 | `control_clear` | i | Removes the binding. | control id | code |
| 759 | `forcefeedback_settings_set` | iifff | Sets a control's force settings. | control id; on; max force; dead zone; linearity (floats) | code |
| 760 | `forcefeedback_settings_get` | ipppp | Reads them. | control id; out on; out max force; out dead zone; out linearity | code |
| 761 | `rumble_mode` | ii | Rumble on or off for a control's device. | control id; 0 = on, 1 = off, 2 = off and forget | code |
| 762 | `rumble_play` | iffff | Runs the two rumble motors. | control id; strength first motor; seconds; strength second motor; seconds (0 seconds = until changed) | code |
| 763 | `control_linearity_set` | if | Sets the curve: value to the power 1 + linearity. | control id; linearity (float) | code |
| 764 | `control_linearity_get` | ip | Reads it. | control id; out float | code |
| 765 | `control_deadzone_set` | if | Sets the dead zone. | control id; 0..1 (float) | code |
| 766 | `control_deadzone_get` | ip | Reads it. | control id; out float | code |
| 767 | `control_gain_set` | if | Sets the gain: value times 2 to the power gain. | control id; gain (float) | code |
| 768 | `control_gain_get` | ip | Reads it. | control id; out float | code |
| 769 | `control_smoothing_set` | iiff | Sets how fast the value may rise and fall. | control id; on; change per second pressing; change per second releasing (floats) | code |
| 770 | `control_smoothing_get` | ippp | Reads it. | control id; out on; out press; out release | code |
| 771 | `control_raw` | ip | Reads the bound input without dead zone or curve. Not used by the game. | control id; out float | code |
| 772 | `control_wheel_lights` | ifff | Sends three numbers to the device by DirectInput Escape, at most once per core.ini ledsupdateperiod. Not used by the game. That they are rpm lights (rpm, first light, red) is a guess. | control id; float; float; float | code |

## Profiles and archives

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 773 | `controllers_load` (closed) | pf | loads the controller descriptions of the folder controllers/ | folder, number | code |
| 774 | `controller_count` (closed) | p | number of controllers | out int | code |
| 775 | `controller_name` (closed) | ip | name of a controller | index, out name | code |
| 776 | `controller_state_get` (closed) | ipipp | state of a controller | index, state, size, ... | guess |
| 777 | `controller_state_changed` (closed) | ipip | state change of a controller | index, state, size, ... | guess |
| 779 | `controller_axes` (closed) | ip | gives the axis values of a controller, not sent by the game (belongs to the controls area) | controller, out floats | code |
| 781 | `folder_list_first` (closed) | pppp | starts a list of the files (or folders with "/") in a folder, loose and packed together (0 = found one) | out list, folder, extension, out name | code |
| 782 | `folder_list_next` (closed) | ip | gives the next name of the list (0 = there was one) | list, out name | code |
| 783 | `folder_list_close` (closed) | i | ends a list | list | code |

## File reading

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 907 | `trainer_new(out,bytes,kinds,limits,fields)` (closed) | pippi | Makes an empty trainer (ghost) recording; 10 slots, handle = slot+1 | out handle; room in bytes (the game uses 1,000,000); field kinds, limits and count, the same lists as message 917 | code |
| 908 | `trainer_delete(trainer)` (closed) | i | Frees a trainer | trainer | code |
| 909 | `trainer_get(trainer,out,time)` (closed) | ipf | Gives the packed state at a moment, blended between the two nearest samples | trainer; out state; time in s | code |
| 910 | `trainer_add(trainer,data,time)` (closed) | ipf | Adds one sample at the end | trainer; packed state data; time in s | code |
| 911 | `trainer_clear(trainer)` (closed) | i | Throws the samples away and keeps the object | trainer | code |
| 912 | `trainer_load(trainer,file,name,version,header,header_size)` (closed) | ippipi | Loads a .trn file with its header | trainer; path; name and version that must match; header out; header size (0x57c) | code |
| 913 | `trainer_info(file,name,version,header,header_size)` (closed) | ppipi | Reads only the header of a .trn file, for lists | path; name; version; header out; header size | code |
| 914 | `trainer_save(trainer,file,name,version,header,header_size)` (closed) | ippipi | Saves a trainer as a .trn file | trainer; path; name; version; header; header size | code |

## Replay (not studied)

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 915 | `replay_new(out,name,version)` (closed) | ppi | Makes a replay object (10 slots; handle = slot+1) | out handle; name up to 9 characters, checked on load; version number | code |
| 916 | `replay_add_items(replay,id,type,size,count)` (closed) | iiiii | Declares a data chunk of plain items in a replay | replay; chunk id chosen by the caller; type 0 list or 1 indexed items stored only when changed; bytes per item; most items | code |
| 917 | `replay_add_packed(replay,id,kinds,limits,fields,count)` (closed) | iippii | Declares a chunk of quantised, bit-packed records (used for the bikes) | replay; chunk id; field kinds; field limits; number of fields; most records | code |
| 918 | `replay_add_grid(replay,id,w,h,cell,tile_w,tile_h,count)` (closed) | iiiiiiii | Declares a chunk holding a grid image, stored as changed tiles, zlib-compressed | replay; chunk id; cells wide; cells high; bytes per cell; tile width; tile height; number of grids | code |
| 919 | `replay_allocate(replay,bytes,loading)` (closed) | ii | Reserves the ring buffer the steps are recorded into | replay; bytes; 1 when a file is about to be loaded | code |
| 920 | `replay_delete(replay)` (closed) | i | Frees a replay object | replay | code |
| 921 | `replay_write_list(replay,id,count,data)` (closed) | iiip | Sets a list chunk for the step being recorded | replay; chunk id; items; data | code |
| 922 | `replay_read_list(replay,id,count_out,data_out)` (closed) | iipp | Reads a list chunk at the play position | replay; chunk id; count out; data out | code |
| 923 | `replay_write_item(replay,id,index,data)` (closed) | iiip | Sets one item of an indexed chunk for the step being recorded | replay; chunk id; item; data | code |
| 924 | `replay_read_item(replay,id,index,out)` (closed) | iiip | Reads one item at the play position | replay; chunk id; item; data out | code |
| 925 | `replay_changed_count(replay,id,out)` (closed) | iip | How many items of an indexed chunk changed in the step just played | replay; chunk id; count out | code |
| 926 | `replay_changed_item(replay,id,n,index_out,data_out)` (closed) | iiipp | Gives the n-th changed item of the step just played | replay; chunk id; n; item index out; data out | code |
| 927 | `replay_write_grid(replay,id,index,data,dirty)` (closed) | iiipp | Sets a grid (terrain state) for the step being recorded | replay; chunk id; grid; cells; one flag per tile that changed | code |
| 928 | `replay_read_grid(replay,id,index,data_out,dirty_out)` (closed) | iiipp | Gives the grid and its changed tiles at the play position | replay; chunk id; grid; pointer to cells out; pointer to tile flags out | code |
| 929 | `replay_write_packed(replay,id,index,flag,data)` (closed) | iiiip | Sets one packed record (one bike) for the step being recorded | replay; chunk id; record; one byte stored with it; data | code |
| 930 | `replay_read_packed(replay,id,index,present_out,data_out)` (closed) | iiipp | Reads one packed record (one bike) at the play position | replay; chunk id; record; present out; data out | code |
| 931 | `replay_packed_times(replay,id,index,used_out,times_out)` (closed) | iiipp | When a packed record (one rider) first and last appears | replay; chunk id; record; used out; first and last time in ms out | code |
| 932 | `replay_marker_add(replay,id_out,kind,a,b,c)` (closed) | ipiiii | Puts a marker on the timeline at the recording position | replay; marker id out; kind (1 session start, 2 lap, 3 straight rhythm heat, 4 contact); three free numbers | code |
| 933 | `replay_marker_close(replay,id,v0,v1,v2,v3)` (closed) | iiiiii | Ends a marker and stores its results (lap time, splits) | replay; marker id; four values | code |
| 934 | `replay_marker_get(replay,id,time_out,v0,v1,v2,v3)` (closed) | iippppp | Reads a marker: its time and four values | replay; marker id; time in ms out; four values out | code |
| 935 | `replay_marker_count(replay,out,kind,a,b,c)` (closed) | ipiiii | Counts the markers that match | replay; count out; kind; three numbers to match | code |
| 936 | `replay_marker_find(replay,id_out,n,kind,a,b,c)` (closed) | ipiiiii | Finds the n-th marker that matches | replay; marker id out; n; kind; three numbers to match | code |
| 937 | `replay_range(replay,start_out,end_out)` (closed) | ipp | Start and end time of what is kept | replay; start in ms out; end in ms out | code |
| 938 | `replay_commit(replay)` (closed) | i | Stores everything written since the last call as one step of 30 ms | replay | code |
| 939 | `replay_seek(replay,time,0)` (closed) | iip | Moves the play position to a time; reads then answer for that moment | replay; time in ms; the game always passes 0 | code |
| 940 | `replay_load(out,file,name,version,header,header_size)` (closed) | pppipi | Loads a .rpy file into a new replay object | handle out; path; expected name; expected version; header out; header bytes | code |
| 941 | `replay_save(replay,file,from,to,header,header_size)` (closed) | ipiipi | Writes a .rpy file, whole or only a part | replay; path; from ms and to ms (-1 = whole); header; header bytes | code |
| 942 | `replay_info(file,name,version,header,header_size,length_out,date_out)` (closed) | ppipipp | Reads only the header of a .rpy file | path; expected name; expected version; header out; header bytes; length in ms out; date out | code |
| 943 | `plugins_load(folder,name,version)` (closed) | ppip | Loads every plugin (*.dlo) of a folder; sent once at start | folder; game name; game version number (8) | code |

## Plugin loader

| Id | Name | Kinds | Does | Arguments | Sure |
|---:|---|---|---|---|---|
| 944 | `plugin_event_init(data,size)` (closed) | pi | Tells the plugins a test event starts (EventInit) | SPluginsBikeEvent_t; bytes | code |
| 945 | `plugin_event_deinit()` (closed) |  | Tells the plugins the event ended (EventDeinit) | none | code |
| 946 | `plugin_run_init(data,size)` (closed) | pi | Tells the plugins the bike is on track (RunInit) | SPluginsBikeSession_t; bytes | code |
| 947 | `plugin_run_deinit()` (closed) |  | Tells the plugins the bike left the track (RunDeinit) | none | code |
| 948 | `plugin_run_start()` (closed) |  | Tells the plugins the simulation started or resumed (RunStart) | none | code |
| 949 | `plugin_run_stop()` (closed) |  | Tells the plugins the simulation paused (RunStop) | none | code |
| 950 | `plugin_run_lap(data,size)` (closed) | pi | Own lap finished (RunLap) | SPluginsBikeLap_t; bytes | code |
| 951 | `plugin_run_split(data,size)` (closed) | pi | Own split crossed (RunSplit) | SPluginsBikeSplit_t; bytes | code |
| 952 | `plugin_run_telemetry(tick,data,size,time,trackpos)` (closed) | ipiff | Bike data; each plugin gets every 1st, 2nd, 5th or 10th tick (100, 50, 20 or 10 Hz) as it asked at start | tick; SPluginsBikeData_t; bytes; time in s; position along the track 0..1 | code |
| 953 | `plugin_race_event(data,size)` (closed) | pi | Race event starts (RaceEvent) | SPluginsRaceEvent_t; bytes | code |
| 954 | `plugin_race_deinit()` (closed) |  | Race event ended (RaceDeinit) | none | code |
| 955 | `plugin_race_add_entry(data,size)` (closed) | pi | A rider joined the event (RaceAddEntry) | SPluginsRaceAddEntry_t; bytes | code |
| 956 | `plugin_race_remove_entry(data,size)` (closed) | pi | A rider left the event (RaceRemoveEntry) | SPluginsRaceRemoveEntry_t; bytes | code |
| 957 | `plugin_race_session(data,size)` (closed) | pi | A session was opened (RaceSession) | SPluginsRaceSession_t; bytes | code |
| 958 | `plugin_race_session_state(data,size)` (closed) | pi | The session's state changed (RaceSessionState) | SPluginsRaceSessionState_t; bytes | code |
| 959 | `plugin_race_lap(data,size)` (closed) | pi | Any rider finished a lap (RaceLap) | SPluginsRaceLap_t; bytes | code |
| 960 | `plugin_race_split(data,size)` (closed) | pi | Any rider crossed a split (RaceSplit) | SPluginsRaceSplit_t; bytes | code |
| 961 | `plugin_race_speed(data,size)` (closed) | pi | Speed trap callback; the handler exists but no game code sends it | data; bytes | code |
| 963 | `plugin_race_communication(data,size)` (closed) | pi | Penalties and rider status changes (RaceCommunication) | SPluginsRaceCommunication_t; bytes | code |
| 964 | `plugin_race_classification(info,info_size,entries,entry_size)` (closed) | pipi | Standings, sent every client frame (RaceClassification) | info (0x10 bytes); bytes; entries (0x24 bytes each); bytes per entry | code |
| 965 | `plugin_race_track_position(count,data,size)` (closed) | ipi | Position of every rider on the track (RaceTrackPosition) | riders; array; bytes per rider | code |
| 966 | `plugin_race_vehicle_data(data,size)` (closed) | pi | Shown data of a rider's bike (RaceVehicleData) | SPluginsRaceVehicleData_t; bytes | code |
| 967 | `plugin_draw(state)` (closed) | i | Asks the plugins what to draw, collects quads and strings (Draw) | state: 0 on track, 1 spectate, 2 replay | code |
| 968 | `plugin_track_centerline(count,segments,race_data)` (closed) | ipp | Hands out the centreline (TrackCenterline) | number of segments; segments; race data block (finish, splits, holeshot positions) | code |
| 969 | `plugin_spectate_vehicles(count,names,current,select_out)` (closed) | ipip | Lets a plugin choose the rider shown; stops at the first plugin that answers 1. Sent only by the replay and spectate scene 0xc3b60 | riders; names; rider shown now; chosen rider out | code |
| 970 | `plugin_spectate_cameras(count,names,current,select_out)` (closed) | ipip | Lets a plugin choose the camera shown; stops at the first plugin that answers 1. Sent only by 0xc3b60 | cameras; names; camera shown now; chosen camera out | code |
| 971 | `plugin_step_info(track_out,unknown_out,bike_out,tick_out)` (closed) | pppp | Gives four values of the physics step being handled (globals 0xe4b35c, 0xe4b338, 0xe4b344, 0xe4b334); used by the 100 Hz telemetry code 0xf1ac0 | outs: track; one value not made out; bike handle; tick number | code |
