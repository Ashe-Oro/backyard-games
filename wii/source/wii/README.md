The Wii platform layer uses `gfx.c` for NTSC video, GX state, textures and fonts, `scene.c` for 3D rendering, and `hud.c` for the HUD and menus. `main.c` runs the loop, rumble, exits and OSReport logging. `input_wpad.c` owns the WPAD queues. See [INPUT.md](../../INPUT.md).

`save_file.c` validates SD save files and rotates the backup. `music_wii.c` plays SD MP3s through ASND. Music pause currently affects the entire mixer. Gameplay uses visual feedback and rumble.
