/* menu.c: Menu and pictures.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "startup.h"
#include "dialogs.h"
#include "events.h"
#include "sound.h"
#include "window.h"
#include "menu.h"
#include "player.h"
#include "level.h"
#include "masks.h"
#include "particles.h"
#include "layers.h"
#include "stubs.h"
#include "anims.h"
#include "screen.h"
#include "display.h"
#include "input.h"
#include "heap.h"
#include "files.h"
#include "netnode.h"
#include "objects.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x40db00: write digits and a few letters as seven-segment figures of 5 by 7 pixels */
void figures_draw(int x, int y, const char *s)
{
    int seg;
    char *p;
    int px;
    const unsigned char *c;

    if (!*s)
        return;
    c = (const unsigned char *)s;
    px = x;
    do {
        p = (char *)screen_pixels + y * screen_pitch + (px << pixel_shift);
        seg = 0;
        switch (*c) {
        case '0': seg = 0x7d; break;
        case '1': seg = 0x50; break;
        case '2': seg = 0x37; break;
        case '3': seg = 0x57; break;
        case '4': seg = 0x5a; break;
        case '6': seg = 0x6f; break;
        case '7': seg = 0x51; break;
        case '8': seg = 0x7f; break;
        case '9': seg = 0x5f; break;
        case 'F': seg = 0x2b; break;
        case 'P': seg = 0x3b; break;
        case '5':
        case 'S': seg = 0x4f; break;
        case 'U': seg = 0x7c; break;
        case 'D': seg = 0x76; break;
        case 'L': seg = 0x2c; break;
        case 'R': seg = 0x7b; break;
        case '-': seg = 2; break;
        case '.':
            if (screen_bpp == 16)
                SEG16(2, 6);
            else
                SEG8(2, 6);
        default:
            seg = 0;
            break;
        }
        if (screen_bpp == 16) {
            if (seg & 1) {
                SEG16(3, 0);
                SEG16(2, 0);
                SEG16(1, 0);
            }
            if (seg & 2) {
                SEG16(3, 3);
                SEG16(2, 3);
                SEG16(1, 3);
            }
            if (seg & 4) {
                SEG16(3, 6);
                SEG16(2, 6);
                SEG16(1, 6);
            }
            if (seg & 8) {
                SEG16(0, 2);
                SEG16(0, 1);
            }
            if (seg & 0x10) {
                SEG16(4, 2);
                SEG16(4, 1);
            }
            if (seg & 0x20) {
                SEG16(0, 5);
                SEG16(0, 4);
            }
            if (seg & 0x40) {
                SEG16(4, 5);
                SEG16(4, 4);
            }
        } else {
            if (seg & 1) {
                SEG8(3, 0);
                SEG8(2, 0);
                SEG8(1, 0);
            }
            if (seg & 2) {
                SEG8(3, 3);
                SEG8(2, 3);
                SEG8(1, 3);
            }
            if (seg & 4) {
                SEG8(3, 6);
                SEG8(2, 6);
                SEG8(1, 6);
            }
            if (seg & 8) {
                SEG8(0, 2);
                SEG8(0, 1);
            }
            if (seg & 0x10) {
                SEG8(4, 2);
                SEG8(4, 1);
            }
            if (seg & 0x20) {
                SEG8(0, 5);
                SEG8(0, 4);
            }
            if (seg & 0x40) {
                SEG8(4, 5);
                SEG8(4, 4);
            }
        }
        px += 6;
        c++;
    } while (*c);
}

/* 0x40c840: display Picture.credits screen for up to 8s or until keypress */
void credits_show(void)
{
    extern int screen_height;           /* 0x4db258 */
    int faded = 0;
    unsigned int deadline;

    screen_clear();
    background_pic = (unsigned char *)library_load((int)"Picture.credits", 10);
    memcpy(game_palette, background_pic + 12, 1024);
    while (key2_queue_pop())
        idle();
    while (key_queue_pop())
        idle();
    deadline = time_ms() + 8000;
    if (byte_44c618)
        sample_play(snd_credits, -1, 0xff, 32, 0);
    do {
        idle();
        if (screen_lock(0)) {
            int y;
            for (y = 0; y < screen_height; y++)
                memcpy((unsigned char *)screen_pixels + y * screen_pitch,
                       background_pic + y * 640 + 0x40c, screen_width);
            screen_unlock(0);
            screen_present(0);
        }
        if (!faded) {
            palette_fade(1);
            faded = 1;
        }
    } while (!key_queue_pop() && time_ms() <= deadline && !quit_flag);
    pool_free_all(10);
    dword_4daba0 = 0;
}

/* 0x41abf0: draw sine-waving sprite-font text string */
void text_draw_wavy(int x, int y, int phase, int amp, const char *str, int anim)
{
    int len = strlen(str);
    int i;

    if (x > 0x4000) {
        int w = 0;
        for (i = 0; i < len; i++) {
            int ch = (unsigned char)str[i] - 0x20;
            if (ch > 0 && sprite_frames[anims[anim].frames[ch]].data)
                w += sprite_frames[anims[anim].frames[ch]].width;
            else
                w += 16;
        }
        if (x == 0x10000)
            x = screen_width - w;
        else
            x = x - 0x8000 + (screen_width / 2 - w / 2);
    }
    y -= 10;
    for (i = 0; i < len; i++) {
        int ch = (unsigned char)str[i] - 0x20;
        if (ch > 0) {
            int f = anims[anim].frames[ch];
            if (sprite_frames[f].data) {
                ((void (*)(void *, int, int))drawer_plain)(
                    sprite_frames[f].data,
                    x + sprite_frames[f].pad_08,
                    y + sine[phase & 0x3ff] / amp + sprite_frames[f].hotspot_y);
                x += sprite_frames[f].width;
            } else {
                x += 16;
            }
        } else {
            x += 16;
        }
        phase += ch * 8;
    }
}

/* 0x41aa50: write text in font anims[set]; x > 0x4000 centres it (0x8000 = middle of the screen), 0x10000 aligns it right;
 * the section sign and a digit change the letter spacing
 *
 * differs: 65 rows: the game keeps x in ebp and s on the stack, ours the other way round */
void text_draw(int x, int y, const char *s, int set)
{
    int len = strlen(s);
    int spacing = 1;
    int g, c, w, i;

    if (x > 0x4000) {
        w = 0;
        for (i = 0; i < len; i++) {
            if ((unsigned char)s[i] == 0xa7) {
                i++;
                spacing = '0' - (unsigned char)s[i];
            } else {
                c = (unsigned char)s[i] - 32;
                if (c > 0) {
                    g = anims[set].frames[c];
                    if (sprite_frames[g].data)
                        w += sprite_frames[g].width + spacing + sprite_frames[g].pad_08 - 6;
                    else
                        w += spacing + 7;
                } else {
                    w += spacing + 7;
                }
            }
        }
        if (x == 0x10000)
            x = screen_width - w;
        else
            x += screen_width / 2 - w / 2 - 0x8000;
    }
    y -= 10;
    i = 0;
    spacing = 1;
    if (s[0] == '#')
        i = 1;
    for (; i < len; i++) {
        if ((unsigned char)s[i] == 0xa7) {
            i++;
            spacing = '0' - (unsigned char)s[i];
        } else {
            c = (unsigned char)s[i] - 32;
            if (c > 0) {
                g = anims[set].frames[c];
                if (sprite_frames[g].data) {
                    ((void (*)(void *, int, int))drawer_plain)(sprite_frames[g].data, x + sprite_frames[g].pad_08, sprite_frames[g].hotspot_y + y);
                    x += sprite_frames[g].pad_08 + spacing + sprite_frames[g].width - 6;
                } else {
                    x += spacing + 7;
                }
            } else {
                x += spacing + 7;
            }
        }
    }
}

/* 0x40c430: blit 640-wide background image + 4 overlay layers to backbuffer and present */
void menu_background_draw(int a, int b)
{
    extern int screen_height;           /* 0x4db258 */
    int y;

    if (screen_lock(0)) {
        for (y = 0; y < screen_height; y++)
            memcpy((unsigned char *)screen_pixels + y * screen_pitch,
                   background_pic + y * 640 + 0x40c, screen_width);
        menu_row_draw(a, 0, b);
        menu_row_draw(a, 1, b);
        menu_row_draw(a, 2, b);
        menu_row_draw(a, 3, b);
        screen_unlock(0);
        screen_present(0);
    }
}

/* 0x40c2f0: draw line row of a menu picture: its left part, dimmed or lit (alt), and the blinking mark when it is chosen (sel) */
void menu_row_draw(int alt, int row, int sel)
{
    int y, src, mark, i;

    if (row == 0)
        y = 0xa9;
    else if (row == 1)
        y = 0xe1;
    else
        y = row == 2 ? 0x119 : 0x150;
    if (alt)
        src = (row + 4) * 47;
    else
        src = row * 47;
    if (sel == row)
        mark = ((time_ms() >> 7) & 1) * 93;
    else
        mark = 46;
    if (alt && row == 3) {
        for (i = 0; i < 46; i++, src++, y++)
            memcpy((char *)screen_pixels + y * screen_pitch + 0x18f, menu_text_pic + src * 640 + 0x40c, 202);
    } else {
        for (i = 0; i < 46; i++, src++, mark++, y++) {
            char *dst = (char *)screen_pixels + y * screen_pitch + 0x18f;
            memcpy(dst, menu_text_pic + src * 640 + 0x40c, 151);
            memcpy(dst + 151, menu_text_pic + mark * 640 + 0x4a3, 48);
        }
    }
}

/* 0x40beb0: draw what lies over player n's view: items, lives, scores, the clock figures and the energy bar
 *
 * SPECULATIVE: num_in() twice in the frame at screen_width - 50. It leaves no code; without it that line has other registers in about
 * 150 forms tried. What the original had there is unknown */
void hud_draw(int n)
{
    char text[80];
    Player *p = &players[n];
    int font, f, t;

    p->hud_tick = fade_tick;
    font = anim_sets[SET_FONT] + 1;
    frame_draw(20, screen_height - 30, 1, 0, anims[anim_sets[SET_PICKUPS] + 1].frames[((unsigned int)game_ticks >> 3) % anims[anim_sets[SET_PICKUPS] + 1].count]);
    if (p->lives <= 0)
        strcpy(text, "X 0");
    else
        sprintf(text, "X %i", p->lives);
    text_draw(40, screen_height - 30, text, font);
    t = (unsigned int)game_ticks >> 2;
    f = anims[anim_sets[SET_PICKUPS] + 2].frames[t % anims[anim_sets[SET_PICKUPS] + 2].count];
    frame_draw(sprite_frames[f].pad_08 + screen_width - 100, screen_height - 50, 1, 0, f);
    if (p->super_batteries <= 0)
        strcpy(text, "X 0");
    else
        sprintf(text, "X %i", p->super_batteries);
    text_draw(screen_width - 60, screen_height - 30, text, font);
    if (!boss_present) {
        frame_draw(50, 30, 1, 0, anims[anim_sets[SET_PANEL] + PANEL_FULL].frames[0]);
        frame_draw(50, 30, 1, 0, anims[anim_sets[SET_PANEL] + PANEL_FULL_TENS].frames[p->full_batteries / 10]);
        frame_draw(50, 30, 1, 0, anims[anim_sets[SET_PANEL] + PANEL_FULL_ONES].frames[p->full_batteries % 10]);
        frame_draw(screen_width - 50, 30, 1, 0, num_in(anims[num_in(anim_sets[SET_PANEL])].frames[0]));
        frame_draw(screen_width - 50, 30, 1, 0, anims[anim_sets[SET_PANEL] + PANEL_EMPTY_TENS].frames[p->empty_batteries / 10]);
        frame_draw(screen_width - 50, 30, 1, 0, anims[anim_sets[SET_PANEL] + PANEL_EMPTY_ONES].frames[p->empty_batteries % 10]);
    }
    frame_draw(screen_width / 2, 30, 1, 0, anims[anim_sets[SET_PANEL] + PANEL_ENERGY].frames[0]);
    if (p->energy > 0) {
        int save;
        int x;

        f = anims[anim_sets[SET_PANEL] + PANEL_ENERGY_BAR].frames[0];
        save = screen_width;
        x = sprite_frames[f].pad_08 + screen_width / 2;
        screen_width = sprite_frames[f].width * p->energy / 7000 + x;
        ((void (*)(void *, int, int))drawer_plain)(sprite_frames[f].data, x, sprite_frames[f].hotspot_y + 30);
        screen_width = save;
    }
    if (fps_on)
        fps_draw();
}

/* 0x40c4f0: the menu: at_start the main menu (start, load, quit), else the one in a level (save, load, quit, back). Sets game_exit_state to what was chosen */
void menu_main(int at_start)
{
    int done;
    int sel, key;

    memcpy(pal_save, game_palette, 0x400);
    skip_menu = 0;
    screen_clear();
    screen_clear();
    memset(game_palette, 0, 0x400);
    palette_set(game_palette, 1);
    idle();
    menu_text_pic = (char *)library_load((int)"Picture.texten", 10);
    background_pic = (unsigned char *)library_load((int)"Picture.basisscherm", 10);
    idle();
    memcpy(game_palette, menu_text_pic + 12, 0x400);
    game_exit_state = EXIT_NONE;
    while (key2_queue_pop())
        idle();
    while (key_queue_pop())
        idle();
    if (at_start && byte_44c618) {
        anim_set_load_all(SET_MENU, 10);
        sample_channels_set(8);
        audio_output_start();
        sleep_ms(dword_44c624);
        sample_play(snd_main_menu_open, -1, 0xff, 0x20, 0);
    }
    sel = 0;
    menu_background_draw(at_start, 0);
    palette_fade(1);
    done = 0;
    do {
        idle();
        menu_background_draw(at_start, sel);
        key = (unsigned short)key2_queue_pop();
        key_queue_pop();
        if (key == 0x126) {
            sel--;
            if (sel < 0)
                sel = 0;
            sample_play(at_start ? snd_main_menu_move : snd_level_menu_move, -1, 0xff, 0x20, 0);
        } else if (key == 0x128) {
            sel++;
            if (sel >= 3 - at_start)
                sel = 3 - at_start;
            sample_play(at_start ? snd_main_menu_move : snd_level_menu_move, -1, 0xff, 0x20, 0);
        } else if (key == VK_ESCAPE) {
            if (sel != 3 - at_start) {
                sel = 3 - at_start;
            } else {
                done = 1;
                if (at_start)
                    game_exit_state = EXIT_QUIT;
            }
        } else if (key == VK_RETURN) {
            done = 1;
            sample_play(at_start ? snd_main_menu_choose : snd_level_menu_choose, -1, 0xff, 0x20, 0);
            if (at_start) {
                if (sel == 0) {
                    strcpy(cur_level.name, "binnen.j2l");
                } else if (sel == 1) {
                    if (file_exists("SAVEGAME.000")) {
                        savegame_read(0);
                        savegame_slot = 0x100;
                    } else {
                        done = 0;
                    }
                } else if (sel == 2) {
                    game_exit_state = EXIT_QUIT;
                }
            } else {
                if (sel == 0) {
                    savegame_write(0);
                } else if (sel == 1) {
                    if (file_exists("SAVEGAME.000")) {
                        savegame_read(0);
                        savegame_slot = 0x100;
                        game_exit_state = EXIT_LEVEL;
                    } else {
                        done = 0;
                    }
                } else if (sel == 2) {
                    game_exit_state = EXIT_QUIT;
                }
            }
        } else if (quit_flag) {
            done = 1;
            game_exit_state = EXIT_QUIT;
        }
    } while (!done);
    if (game_exit_state == EXIT_QUIT && at_start) {
        palette_fade(-1);
        credits_show();
    }
    pool_free_all(10);
    dword_4daba0 = 0;
    palette_fade(-1);
    screen_clear();
    screen_clear();
    memcpy(game_palette, pal_save, 0x400);
    palette_apply();
}

/* 0x41dc90: build the window's menu from its table: submenus, ticks, and the colour depths and sizes the display can do */
void menu_build(void)
{
    MenuDef *item = menu_table;
    int last = -1;
    int n = 0;
    MENUITEMINFO mii;
    HMENU menus[8];
    int pos[8];
    char buf[128];
    int depth, type, i;
    VideoMode38 *m;
    UINT state;

    if (video_system == 5)
        return;
    if (value_453b8c)
        ((void (*)(int))value_453b8c)(0);
    while (DeleteMenu(window_menu, 0, MF_BYPOSITION))
        ;
    if (flag_4548b0)
        return;
    depth = 0;
    menus[0] = window_menu;
    pos[0] = 0;
    for (; (item->id & 0xff) != 0x11; item++) {
        if (item->id & 0x8000)
            continue;
        memset(&mii, 0, sizeof(mii));
        mii.cbSize = sizeof(mii);
        mii.fMask = MIIM_STATE | MIIM_ID | MIIM_TYPE;
        mii.fType = 0;
        mii.wID = (item - menu_table) + 0x9dd0;
        type = item->id & 0xff;
        if (type != 2 && type != 0x10) {
            mii.dwTypeData = item->text;
            mii.cch = strlen(item->text);
        }
        if (item->id & 0x1000)
            mii.fState |= 3;
        if (item->id & 0x6000)
            mii.fState |= 8;
        if (item->id & 0x4000)
            mii.fType = 0x200;
        if (type == 0x10 && last == 0x10)
            type = 0;
        switch (type) {
        case 0:
            break;
        case 1:
            menus[depth + 1] = CreateMenu();
            pos[depth + 1] = 0;
            mii.hSubMenu = menus[depth + 1];
            mii.fMask |= MIIM_SUBMENU;
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            depth++;
            last = 1;
            break;
        case 2:
            if (last == 0x10)
                RemoveMenu(menus[depth], --pos[depth], MF_BYPOSITION);
            last = 2;
            depth--;
            break;
        case 0x10:
            mii.fType = MFT_SEPARATOR;
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            last = 0x10;
            break;
        case 0x22:
            if (*(char *)item->ptr)
                mii.fState |= 8;
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            last = 0x22;
            break;
        case 0x23:
            if (*(char *)item->ptr & (char)item->value)
                mii.fState |= 8;
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            last = 0x23;
            break;
        case 0x24:
            if (*(int *)item->ptr & item->value)
                mii.fState |= 8;
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            last = 0x24;
            break;
        case 0x25:
            if (*(int *)item->ptr == item->value)
                mii.fState |= 8;
            mii.fType |= 0x200;
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            last = 0x25;
            break;
        case 0x42:
            if (!byte_44c618)
                mii.fState |= 3;
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            last = 0x42;
            break;
        case 0x43:
            if (!byte_44c618)
                mii.fState |= 3;
            if (!music_volume_scale)
                mii.fState |= 8;
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            last = 0x43;
            break;
        case 0x44:
            if (!byte_44c618)
                mii.fState |= 3;
            if (!sfx_volume_scale)
                mii.fState |= 8;
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            last = 0x44;
            break;
        case 0x46:
            if (byte_453bcc) {
                mii.fState |= 8;
                InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
                last = 0x46;
            } else {
                InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
                last = 0x46;
            }
            break;
        case 0x30:
            if (!mode_change_cb)
                break;
            state = mii.fState;
            mii.fType |= 0x200;
            mii.dwTypeData = buf;
            for (i = 0; i < 4; i++) {
                if (dword_4548c4 & (1 << i)) {
                    mii.fState = state | (screen_bpp / 8 - 1 == i) * 8;
                    if (!(dword_4548c8 & (1 << i)))
                        mii.fState |= 3;
                    mii.wID = 0xa028 + i;
                    sprintf(buf, item->text, (i + 1) * 8);
                    mii.cch = strlen(buf);
                    InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
                    last = 0x30;
                }
            }
            break;
        case 0x31:
            if (!mode_filter_cb)
                break;
            state = mii.fState;
            mii.fType |= 0x200;
            mii.dwTypeData = buf;
            mii.fMask |= MIIM_DATA;
            for (i = mode_cnt - 1, m = &video_modes[i]; i >= 0; i--, m--) {
                if (m->kind == 4 && dd_alt)
                    break;
                if (m->kind == 4 && m->bpp == screen_bpp && mode_filter_cb(m)) {
                    if (n == 64)
                        break;
                    sprintf(buf, item->text, m->width, m->height);
                    mii.dwItemData = gdi_res[i];
                    mii.fState = state | ((m->width == screen_width && m->height == screen_height) << 3);
                    mii.cch = strlen(buf);
                    mii.wID = 0xa032 + n;
                    menu_modes[n++] = (((unsigned char)*(int *)&video_system << 12 | (unsigned short)m->height) << 16) | (unsigned short)m->width;
                    InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
                    last = 0x31;
                }
            }
            break;
        case 0x32:
            if (!mode_filter_cb)
                break;
            mii.dwTypeData = buf;
            for (i = mode_cnt - 1, m = &video_modes[i]; i >= 0; i--, m--) {
                if (m->kind == 5 && m->bpp == screen_bpp && mode_filter_cb(m)) {
                    if (n == 64)
                        break;
                    sprintf(buf, item->text, m->width, m->height, "DirectDraw");
                    mii.wID = 0xa032 + n;
                    mii.cch = strlen(buf);
                    menu_modes[n++] = ((m->kind << 12 | (unsigned short)m->height) << 16) | (unsigned short)m->width;
                    InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
                    last = 0x32;
                }
            }
            break;
        case 0x33:
            if (window_scale_mode != 3)
                break;
            if (free_scale)
                mii.fState |= 8;
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            last = 0x33;
            break;
        default:
            InsertMenuItem(menus[depth], pos[depth]++, 1, &mii);
            last = type;
            break;
        }
    }
    SetMenu(main_window, window_menu);
    DrawMenuBar(main_window);
}
