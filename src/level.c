/* level.c: Levels and the game loop.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "events.h"
#include "startup.h"
#include "files.h"
#include "netnode.h"
#include "objects.h"
#include "sound.h"
#include "display.h"
#include "anims.h"
#include "level.h"
#include "menu.h"
#include "dialogs.h"
#include "masks.h"
#include "player.h"
#include "heap.h"
#include "window.h"
#include "screen.h"
#include "input.h"
#include "layers.h"
#include "stubs.h"
#include "particles.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x41b140 */
void loading_screen_end(void)
{
    if (!flag_453bc8)
        timer_callback_set(200, 0, 1);
    pool_free_all(10);
    value_4c5434 = 0;
}

/* 0x423bb0: seed the RNG ring from the 256-byte table at 0x44b8b0 */
void rnd_seed(int seed)
{
    int i;

    for (i = 0; i < 0x104; i++)
        rnd_table[i] = rnd_seed_table[(i + seed) & 0xff];
    rnd_index = seed & 0xff;
}

extern int frame_count;                /* 0x4d58e8: not in a header, other functions need it declared inside them */

/* 0x401860: main in-level gameplay loop (fixed 70Hz logic + render + pause/menu) */
void level_loop(void)
{
    extern int screen_height;           /* 0x4db258 */
    int arr1[5], arr2[5];
    int i;
    int ticks;

    time_ms();
    for (i = 0; i < 5; i++) {
        arr1[i] = 0;
        arr2[i] = 0;
    }
    joystick_init();
    dword_4b1120 = 4;
    dword_4dac48 = 0;
    game_exit_state = EXIT_NONE;
    game_ticks = 0;
    frame_count = 0;
    rnd_seed(0);
    nothing_401560(0);
    fade_tick = timer_get() - 1;
    animated_tiles_update();
    log_printf("***gameloop started***");
    do {
        idle();
        ticks = timer_get() - fade_tick;
        if (ticks > 35) {
            log_printf("Timer SYNC: AIFrames %d RenderFrame %d", ticks, fade_tick);
            ticks = 1;
        }
        while (ticks > 0) {
            idle();
            ticks--;
            if ((!byte_453bcc && !game_paused && !dword_4dac48 && !dword_4daba0) || dword_4b12e8 > 0) {
                game_ticks++;
                cur_level.skip_frame = (ticks > 0) ? 1 : 0;
                game_tick();
            }
            if (game_paused)
                level_keys(0);
        }
        if (dword_4daba0) {
            if (byte_44c618) {
                music_stop();
                sound_stop_all();
            }
            menu_main(0);
            if (game_exit_state)
                break;
            if (byte_44c618)
                music_start();
        }
        fade_tick = timer_get();
        if (screen_lock(0)) {
            frame_count++;
            player_view_draw(0);
            if ((game_paused || byte_453bcc) && !dword_4b12e8) {
                text_draw_wavy(0x8000, screen_height / 2, fade_tick << 3, 0x2000, "PAUZE", anim_sets[SET_FONT] + 1);
                if (!sound_paused) {
                    music_stop();
                    volumes_mute();
                }
                sound_paused = 1;
            } else if (sound_paused) {
                music_start();
                music_fade(1);
                sound_paused = 0;
            }
            if (screenshot_wanted)
                screenshot_save();
            screen_unlock(0);
            screen_present(0);
        }
    } while ((game_exit_state == EXIT_NONE || (game_exit_state & 0x8000)) && !quit_flag);
    log_printf("***gameloop ended after %u gameticks", game_ticks);
}

/* 0x4015b0: per-tick game update */
void game_tick(void)
{
    if (!cur_level.skip_frame) {
        sound_reap();
        sprite_queue_clear();
    }
    if (!byte_453bcc && !game_paused && !dword_4dac48 && !dword_4daba0)
        level_keys(0);
    player_tick(0);
    if (cur_level.won_ticks == 1 && music_on)
        music_stop();
    if (cur_level.won_ticks)
        cur_level.won_ticks++;
    objects_update();
    if (!cur_level.skip_frame)
        player_draw(0);
    animated_tiles_update();
    particles_update();
    sounds_update();
}

/* 0x41b010: load and display level loading screen picture */
void loading_screen_show(void)
{
    extern int screen_height;           /* 0x4db258 */
    unsigned char *pic;
    int y;

    memcpy(pal_save, game_palette, 1024);
    if (strstr(strupr(cur_level.name), "BINNEN"))
        pic = (unsigned char *)library_load((int)"Picture.Level1b", 10);
    else if (strstr(strupr(cur_level.name), "RAIN"))
        pic = (unsigned char *)library_load((int)"Picture.Level2b", 10);
    else
        pic = (unsigned char *)library_load((int)"Picture.Level3b", 10);
    loading_pic = pic;
    memcpy(game_palette, pic + 12, 1024);
    palette_apply();
    idle();
    if (screen_lock(0)) {
        for (y = 0; y < screen_height; y++)
            memcpy((unsigned char *)screen_pixels + y * screen_pitch,
                   loading_pic + 0x40c + y * screen_width, screen_width);
        screen_unlock(0);
        screen_present(0);
    }
    if (!flag_453bc8)
        timer_callback_set(200, (int)one_41b130, 1);
}

/* 0x401ad0: load and run levels until exit or quit */
void levels_run(void)
{
    int err;

    player_reset(0);
    dword_4daba0 = 0;
    cur_level.in_level = 1;
    skip_menu = 0;
    do {
        game_exit_state = EXIT_NONE;
        ((void (*)(int))loading_screen_show)(0);
        anims_reset();
        err = level_open(cur_level.name);
        if (err != 0) {
            switch (err) {
            case -1:
                if (dword_4b12e8 > 0)
                    error_dialog("Downloading from changed content not supported yet!");
                else
                    error_reinstall("Could not find level file or tileset for level \"%s\".", cur_level.name);
                break;
            case -3:
            case -5:
            case -6:
            case -8:
            case -9:
                error_reinstall("Could not load level file \"%s\" because the level file or tileset has been damaged.", cur_level.name);
                break;
            case -4:
                error_reinstall("The level file \"%s\" cannot be loaded because of a version conflict.", cur_level.name);
                break;
            case -7:
                error_fixable("There is not enough memory to load the level file \"%s\".", cur_level.name);
                break;
            }
        }
        loading_screen_end();
        music_load_level();
        viewports_setup();
        objects_init();
        idle();
        player_find_start(0);
        player_level_reset(0);
        if (savegame_slot >= 256) {
            log_printf("load events");
            savegame_read(savegame_slot);
        } else {
            events_init(0);
        }
        savegame_slot = 0;
        dword_4dabac = 0;
        music_play_level();
        screen_clear();
        palette_apply();
        level_loop();
        screen_clear();
        if (byte_44c618)
            sound_shutdown();
        anims_reset();
        if (game_exit_state == EXIT_LEVEL)
            game_exit_state = EXIT_NONE;
    } while (game_exit_state == EXIT_NONE && !quit_flag);
    cur_level.in_level = 0;
    if (!quit_flag)
        game_exit_state = EXIT_NONE;
    tile_strip_free();
}

/* 0x410290: open .j2l level file, parse via level_load, and log any error */
int level_open(char *name)
{
    char path[260];
    File *f;
    int err;

    strcpy(path, name);
    if (strrchr(path, '.') && strrchr(path, '.') > strrchr(path, '\\'))
        *strrchr(path, '.') = '\0';
    strcat(path, ".j2l");
    f = file_open_read(path);
    if (!f)
        error_reinstall("Could not find the level file %s.", path);
    err = level_load(f, path, file_size(f));
    file_close(f);
    switch (err) {
    case -1:
        log_printf("Warning! LoadLevel(%s): File not found", name);
        break;
    case -3:
        log_printf("Warning! LoadLevel(%s): Header corrupt", name);
        break;
    case -4:
        log_printf("Warning! LoadLevel(%s): Incorrect version", name);
        break;
    case -5:
        log_printf("Warning! LoadLevel(%s): Premature end of file", name);
        break;
    case -6:
        log_printf("Warning! LoadLevel(%s): CRC error, file corrupt", name);
        break;
    case -7:
        log_printf("Warning! LoadLevel(%s): Out of memory", name);
        break;
    case -8:
        log_printf("Warning! LoadLevel(%s): Decompression error", name);
        break;
    case -9:
        log_printf("Warning! LoadLevel(%s): File corrupt", name);
        break;
    }
    return err;
}

/* 0x41b240: write compressed savegame to SAVEGAME.%03u or SAVEGAME.TMP */
int savegame_write(int slot)
{
    char fname[20];
    File *f;
    int ret = 0;

    if (slot < 0)
        memcpy(fname, str_44afc8, 13);
    else
        sprintf(fname, "SAVEGAME.%03u", slot);

    f = ((File *(*)(const char *, int))file_open_write)(fname, 1);
    if (f) {
        int i;
        slot = *(int *)(ver_str + 2);
        file_write(f, &slot, 4);
        file_write(f, cur_level.name, 32);
        file_write(f, lvl_name, 32);
        file_write(f, &game_ticks, 4);
        packed_write(f, &players[0], sizeof(Player));
        packed_write(f, &cur_level.field_00, 0xa0);
        file_write(f, &object_count, 4);
        for (i = 1; i < object_count; i++) {
            void (*beh)(int) = objects[i].behavior;
            if (beh != 0) {
                int rel = (int)beh - (int)nothing_401560;
                file_write(f, &rel, 4);
                file_write(f, (char *)&objects[i] + 4, sizeof(Object) - 4);
            } else {
                file_write(f, &objects[i], 4);
            }
        }
        packed_write(f, event_map_rows[0], event_map_size);
        packed_write(f, layer_words, dword_4a87c8);
        packed_write(f, charge_levels, 0x100);
        packed_write(f, trigger_counts, 0x100);
        packed_write(f, id_objects, 0x400);
        packed_write(f, water_ids, 0x80);
        if (file_take_flag6(f)) {
            log_printf("Warning: file save error");
            ret = -2;
        }
        file_close(f);
    } else {
        ret = -1;
    }
    return ret;
}

/* 0x41b450: read a saved game; -1 SAVEGAME.TMP, 256 and up also the level's state; 0, or -1 when there is none */
int savegame_read(int slot)
{
    int ver = *(int *)(ver_str + 2);
    char fname[40];
    File *f;
    int i, v;

    if (slot < 0)
        memcpy(fname, str_44afc8, 13);
    else if (slot >= 256)
        sprintf(fname, "SAVEGAME.%03u", slot - 256);
    else
        sprintf(fname, "SAVEGAME.%03u", slot);
    f = file_open_read(fname);
    if (!f)
        return -1;
    file_read(f, &v, 4);
    if (v != ver) {
        file_close(f);
        return -1;
    }
    file_read(f, cur_level.name, 32);
    file_read(f, lvl_name, 32);
    file_read(f, &game_ticks, 4);
    packed_read(f, &players[0], sizeof(Player));
    packed_read(f, &cur_level.field_00, 0xa0);
    if (slot >= 256 || slot < -1) {
        file_read(f, &object_count, 4);
        for (i = 1; i < object_count; i++) {
            int rel;
            file_read(f, &rel, 4);
            if (rel) {
                objects[i].behavior = (void (*)(int))((char *)nothing_401560 + rel);
                file_read(f, (char *)&objects[i] + 4, sizeof(Object) - 4);
            }
        }
        packed_read(f, event_map_rows[0], event_map_size);
        packed_read(f, layer_words, dword_4a87c8);
        packed_read(f, charge_levels, 0x100);
        packed_read(f, trigger_counts, 0x100);
        packed_read(f, id_objects, 0x400);
        packed_read(f, water_ids, 0x80);
    }
    if (file_take_flag6(f))
        log_printf("Warning: file load error");
    file_close(f);
    return 0;
}

/* 0x40f570: the keys of a running level (pause, escape, F1, tab, F12) and the typed cheat words (docs/research/input.md) */
void level_keys(int n)
{
    int key, c, i, k;

    key = (unsigned short)key2_queue_pop();
    player_input_poll(n);
    if (keys_held[VK_PAUSE]) {
        if (!pause_held) {
            game_paused = !game_paused;
            pause_held = 1;
        }
    } else if (pause_held) {
        pause_held = 0;
        game_paused = !game_paused;
    }
    if (key == VK_ESCAPE)
        dword_4daba0 = 1;
    else if (key == VK_F1)
        flag_4d7ec0 = 1;
    else if (key == VK_TAB)
        fps_on = !fps_on;
    else if (key == VK_F12)
        screenshot_wanted = 1;
    c = key_queue_pop();
    if (cheat_len <= 1) {
        if (c == 'h') {
            cheat_buf[cheat_len] = key;
            cheat_len++;
            cheat_buf[cheat_len] = 0;
        } else if (c >= 'a' && c <= 'z') {
            cheat_len = 0;
            memset(cheat_buf, 0, 32);
        } else if (key == VK_BACK && cheat_len > 0) {
            cheat_len--;
            cheat_buf[cheat_len] = 0;
        }
        return;
    }
    if (key == VK_SPACE || key == VK_RETURN) {
        cheat_len = 0;
        memset(cheat_buf, 0, 32);
    } else if (key == VK_BACK) {
        cheat_len--;
        cheat_buf[cheat_len] = 0;
    }
    if (c < 'a' || c > 'z')
        return;
    if (c == 'h' && cheat_buf[cheat_len - 1] == 'h') {
        memset(cheat_buf, 0, 32);
        cheat_buf[0] = 'h';
        cheat_buf[1] = 'h';
        cheat_len = 2;
        return;
    }
    cheat_buf[cheat_len] = c;
    cheat_len++;
    cheat_buf[cheat_len] = 0;
    for (i = 0; i < 12; i++) {
        if (stricmp(cheat_buf, cheat_words[i]) != 0)
            continue;
        players[0].cheats_used++;
        if (i == 0) {
            players[0].fly_cheat = !players[0].fly_cheat;
        } else if (i == 1) {
            players[0].energy = -1;
        } else if (i == 2) {
            players[0].jezus_ticks = players[0].jezus_ticks > 0 ? 0 : 21000;
        } else if (i == 3) {
            game_exit_state = EXIT_LEVEL;
            strcpy(cur_level.name, next_level);
        } else if (i == 4) {
            players[0].super_batteries = 4;
        } else if (i == 5) {
            players[0].energy = ENERGY_FULL;
            if (players[0].lives < 0)
                players[0].lives = 0;
        } else if (i == 6) {
            players[0].full_batteries = 15;
        } else if (i == 7) {
            for (k = 1; k < object_count; k++) {
                if (objects[k].behavior == obj_freddy) {
                    if (near_player(objects[k].x, objects[k].y)) {
                        sound_play(objects[k].x, objects[k].y, SOUND_SHATTER, 100, 0);
                        object_shatter(k, 2);
                    }
                    object_free(k);
                }
            }
        } else if (i == 8) {
            for (k = 1; k < object_count; k++) {
                if (objects[k].behavior == obj_sucker_orange || objects[k].behavior == obj_sucker_red) {
                    if (near_player(objects[k].x, objects[k].y)) {
                        sound_play(objects[k].x, objects[k].y, SOUND_SHATTER, 100, 0);
                        object_shatter(k, 2);
                    }
                    object_free(k);
                }
            }
        } else if (i == 9) {
            k = 0;
            memset(charge_levels, 0xff, 256);
            for (; k < 256; k++)
                trigger_counts[k]++;
        } else if (i == 10) {
            players[0].smoke_cheat = !players[0].smoke_cheat;
        } else if (i == 11) {
            players[0].lives++;
        }
        cheat_len = 0;
        memset(cheat_buf, 0, 32);
    }
}

/* 0x4106a0: load a level of len bytes: header, events, tile words, layer maps, animated tiles and its tileset; 0 or an error */
int level_load(File *f, char *path, int len)
{
    LevelFileHdr hdr;
    char title[128];
    unsigned short *map, *buf;
    int i, j, wait, total, count, err;
    unsigned int k, n;
    unsigned short *fr;

    cur_level.snd_far = cur_level.snd_far_y = 0x7fffffff;
    memset(charge_levels, 0, 256);
    memset(trigger_counts, 0, 256);
    cur_level.won = 0;
    cur_level.won_ticks = 0;
    cur_level.field_34 = 0;
    sound_num = 0;
    sound_bytes = 0;
    file_read(f, &hdr, 8);
    idle();
    if (memcmp(hdr.magic, level_magic, 8) != 0)
        return -3;
    file_read(f, hdr.name, sizeof(hdr) - 8);
    if (hdr.version != 0x202) {
        log_printf("LEVEL: Level \"%s\" has version %u.%02x, not compatible with newest version %u.%02x", path, (unsigned char)(hdr.version >> 8), hdr.version & 0xff, 2, 2);
        return -4;
    }
    sprintf(title, "%s - %s", default_title, hdr.name);
    window_set_title(title);
    if (hdr.file_len != len)
        return -5;
    if (hdr.crc != file_crc32(f, len - sizeof(hdr)))
        return -6;
    err = file_read_packed(f, &level_info, hdr.info_len, hdr.info_comp);
    if (err)
        return err;
    cur_level.field_4c = level_info.field_09;
    cur_level.field_54 = cur_level.field_50 = level_info.field_0a;
    cur_level.split_vert = level_info.split_vert;
    cur_level.field_58 = 1;
    layers_setup();
    event_map_size = hdr.events_len;
    event_map_rows = pool_alloc(0, layer3_h * 4);
    event_map_rows[0] = pool_alloc(0, event_map_size);
    err = file_read_packed(f, event_map_rows[0], hdr.events_len, hdr.events_comp);
    if (err)
        return err;
    for (i = 1; i < layer3_h; i++)
        event_map_rows[i] = event_map_rows[i - 1] + layer3_w;
    layer_words = pool_alloc(0, hdr.words_len);
    dword_4a87c8 = hdr.words_len;
    err = file_read_packed(f, layer_words, hdr.words_len, hdr.words_comp);
    if (err)
        return err;
    map = pool_alloc(0, hdr.map_len);
    err = file_read_packed(f, map, hdr.map_len, hdr.map_comp);
    if (err)
        return err;
    for (i = 0; i < 8; i++) {
        int w = (int)(layer_tw[i] + 3) >> 2;
        int h = layer_h[i];

        layer_map_data[i] = (int)map;
        if (layer_vis[i])
            map += h * w;
        layer_map[i] = pool_alloc(0, h * 4);
        for (j = 0; j < h; j++)
            layer_map[i][j] = j * w + (unsigned short *)layer_map_data[i];
        idle();
    }
    for (i = 0; i < level_info.anim_count; i++) {
        n = level_info.anim[i].wait_random ? 4 : 1;
        count = level_info.anim[i].count;
        buf = pool_begin(0, 0x1000);
        total = 0;
        if (!(i & 0xf))
            idle();
        for (k = 0; k < n; k++) {
            AnimDef *q = &level_info.anim[i];

            j = ((rnd() & 0x7fff) - 0x3fff) * level_info.anim[i].wait_random / 0x4000;
            if (j + q->wait < 0)
                wait = 0;
            else
                wait = j + level_info.anim[i].wait;
            fr = level_info.anim[i].frames;
            for (j = 0; j < count; j++, total++)
                buf[total] = fr[j];
            if (level_info.anim[i].ping_pong) {
                for (j = 0; j < level_info.anim[i].turn_wait; j++, total++)
                    buf[total] = buf[total - 1];
                for (j = count - 1; j >= 0; j--, total++)
                    buf[total] = fr[j];
            }
            for (j = 0; j < wait; j++) {
                buf[total] = buf[total - 1];
                total++;
            }
        }
        *(unsigned short **)level_info.anim[i].frames = buf;
        level_info.anim[i].count = total;
        pool_end(0, total * 2);
    }
    err = tileset_open(level_info.tileset);
    if (err)
        return err;
    tile_strip_upload();
    colour_tables_make();
    tiles_mirror();
    texture_background_draw();
    return 0;
}
