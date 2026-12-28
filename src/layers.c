/* layers.c: Tiles and layers.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "player.h"
#include "display.h"
#include "heap.h"
#include "particles.h"
#include "menu.h"
#include "objects.h"
#include "layers.h"
#include "netnode.h"
#include "dialogs.h"
#include "startup.h"
#include "window.h"
#include "masks.h"
#include "stubs.h"
#include "sound.h"
#include "input.h"
#include "anims.h"
#include "files.h"
#include "screen.h"
#include "level.h"
#include "events.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x415220 */
void tile_strip_free(void)
{
    tile_strip_set(0, 0);
}

/* 0x40c9a0: two arguments in ecx/edx; one routine when both flags are set */
int __fastcall layer_draw_floor(int a, int b)
{
    if (mmx_on && flag_453b58)
        return layer_draw_persp_mmx(a, b);
    return layer_draw_persp(a, b);
}

/* 0x415c50: free loaded surfaces in section_surfaces and tile_cache_surface, release pool 3 */
void tile_cache_free(void)
{
    int i;

    if (!section_surfaces_loaded)
        return;
    for (i = 0; i < section_surface_count; i++)
        if (section_surfaces[i])
            surface_free(section_surfaces[i]);
    if (tile_cache_surface)
        surface_free(tile_cache_surface);
    pool_free_all(3);
    section_surfaces_loaded = 0;
}

/* 0x415f80: look up or upload 32x32 tile into 8-slot tile_cache_surface cache */
RECT * __fastcall tile_cache_get_tile(int tile_id)
{
    int i;
    int slot;
    unsigned char *src, *dst;

    if (((unsigned char *)tile_cache_surface)[0x38]) {
        for (i = 0; i < 8; i++)
            tile_cache_ids[i] = -1;
        ((unsigned char *)tile_cache_surface)[0x38] = 0;
    }
    tile_rect.top = 0;
    tile_rect.bottom = 32;
    for (i = 0; i < 8; i++) {
        if (tile_cache_ids[i] == tile_id) {
            tile_rect.left = i << 5;
            tile_rect.right = (i + 1) << 5;
            return &tile_rect;
        }
    }
    slot = tile_cache_idx;
    tile_cache_ids[slot] = tile_id;
    tile_rect.left = slot << 5;
    tile_rect.right = (slot + 1) << 5;
    surface_lock(tile_cache_surface);
    dst = (unsigned char *)((SurfaceWrap *)tile_cache_surface)->pixels + (tile_cache_idx << 5);
    src = tile_gfx[tile_id];
    for (i = 0; i < 32; i++) {
        memcpy(dst, src, 32);
        dst += ((SurfaceWrap *)tile_cache_surface)->pitch;
        src += 32;
    }
    surface_unlock(tile_cache_surface);
    surface_set_colorkey(tile_cache_surface, 0);
    tile_cache_idx = (tile_cache_idx + 1) & 7;
    return &tile_rect;
}

/* 0x415a30: allocate hardware tile-cache and section-cache surfaces in VRAM */
void tile_cache_create(void)
{
    extern int screen_height;           /* 0x4db258 */
    CacheState1c *st = &section_cache;
    SurfDescInit tile_desc;
    SurfDescInit sect_desc;
    int rows_per_surf;
    int sections;
    int i;

    sect_desc.mem_type = 1;
    sect_desc.width = 128;
    sect_desc.height = 0;
    sect_desc.bpp = 0;
    sect_desc.flags = 0;
    sect_desc.r_mask = 0;
    sect_desc.g_mask = 0;
    sect_desc.b_mask = 0;

    tile_desc.mem_type = 1;
    tile_desc.width = 256;
    tile_desc.height = 32;
    tile_desc.bpp = 0;
    tile_desc.flags = 0;
    tile_desc.r_mask = 0;
    tile_desc.g_mask = 0;
    tile_desc.b_mask = 0;

    sections = dword_4a87c8 >> 3;
    rows_per_surf = screen_height / 32;

    tile_cache_surface = (void *)surface_create_default(&tile_desc);
    if (!tile_cache_surface)
        error_fixable("Cannot create a tiles cache surface sized 256x32 in the video memory");
    for (i = 0; i < 8; i++)
        tile_cache_ids[i] = -1;
    memset(st, 0, sizeof(CacheState1c));
    st->count = sections;
    st->total = 0;
    st->surf_count = 0;
    st->tbl = (TileCache1c *)(((unsigned int)pool_alloc(3, sections * sizeof(TileCache1c) + 0x3c) + 0x1f) & ~0x1f);
    st->free_slots = (TileFree8 *)pool_alloc(3, max_cache * sizeof(TileFree8));
    st->surfaces = (void **)pool_alloc(3, max_cache * sizeof(void *));
    for (i = 0; i < sections; i++)
        st->tbl[i].slot_b = -1;
    ddraw_err_silent = 1;
    sect_desc.height = rows_per_surf << 5;
    while (st->total < max_cache) {
        void *surf = (void *)surface_create_default(&sect_desc);
        if (!surf)
            break;
        st->surfaces[st->surf_count] = surf;
        st->surf_count++;
        for (i = 0; i < rows_per_surf; i++) {
            st->free_slots[st->total].slot_b = i << 5;
            st->free_slots[st->total].slot_a = (int)surf;
            st->total++;
            if (st->total == max_cache)
                break;
        }
        surface_set_colorkey(surf, 0);
    }
    ddraw_err_silent = 0;
    section_surfaces_loaded = 1;
    st->free_count = st->total;
    log_printf("CACHE: Created section cache with %u entries", st->total);
}

/* 0x41c040: allocate tile/data buffer with OOM dialog retry and copy via fast_memcpy */
void tile_strip_set(int a, int b)
{
    unsigned int size;
    void *ptr;

    if (tile_strip_buf) {
        LocalFree(tile_strip_buf);
        tile_strip_buf = 0;
    }
    if (a && b) {
        size = (unsigned int)b << 7;
        ptr = LocalAlloc(LPTR, size);
        if (!ptr) {
            unsigned int t0, now;
            LARGE_INTEGER cnt1, cnt2;
            unsigned char was_dd;
            int ret;

            log_printf("WIN: Could not allocate %u KB memory block, negotiating with user");
            if (timer_qpc_ok) {
                QueryPerformanceCounter(&cnt1);
                __asm {
                    mov edx, cnt1.HighPart
                    mov eax, cnt1.LowPart
                    div timer_freq
                    mov cnt1.LowPart, eax
                }
                now = cnt1.LowPart;
            } else {
                now = timeGetTime();
            }
            t0 = now - timer_base_ms;
            was_dd = (unsigned char)(video_system == 5);
            if (was_dd)
                display_suspend(0);
            ret = DialogBoxParamA(app_instance, MAKEINTRESOURCEA(0x8f), main_window, dlg_memory_proc, size);
            if (was_dd)
                display_resume();
            if (timer_qpc_ok) {
                QueryPerformanceCounter(&cnt2);
                __asm {
                    mov edx, cnt2.HighPart
                    mov eax, cnt2.LowPart
                    div timer_freq
                    mov cnt2.LowPart, eax
                }
                now = cnt2.LowPart;
            } else {
                now = timeGetTime();
            }
            timer_pause += (now - t0) - timer_base_ms;
            if (ret) {
                log_printf("WIN: Memory block succesfully allocated");
                ptr = (void *)ret;
            } else {
                log_printf("WIN: Amnesia Error: Out of memory, user canceled memory request");
                program_exit();
                ptr = 0;
            }
        }
        tile_strip_buf = ptr;
        tile_strip_blocks = b;
        fast_memcpy(ptr, (const void *)a, size);
    }
    window_update_title(main_window, window_state);
}

/* 0x411450: configure viewport bounds/grid and dispatch hardware, MMX, or software layer renderer */
void __fastcall layers_draw(int viewport_idx, RECT *rc)
{
    int w, h, x0, y0;
    SurfaceWrap *s;

    vp_cur = viewport_idx;
    w = (rc->right - rc->left - dword_4d7d00) & ~1;
    layer_view_w = w;
    h = (rc->bottom - dword_4d7d00 / 2 - rc->top) & ~1;
    vp_w_m128 = w - 128;
    layer_view_h = h;
    vp_h_m32 = h - 32;
    x0 = rc->left + dword_4d7d00 / 2;
    vp_rect.left = x0;
    y0 = rc->top + dword_4d7d00 / 4;
    vp_rect.top = y0;
    vp_rect.right = x0 + w;
    vp_rect.bottom = y0 + h;
    vp_cols = (w + 255) >> 7;
    vp_rows = (h + 63) >> 5;
    layer_sections_collect();
    layer_masks_make();
    if (tile_cache_on && hw_accel && byte_45488d == 1) {
        s = (SurfaceWrap *)surface_get(1, 1);
        if (!section_surfaces_loaded)
            tile_cache_create();
        layers_draw_cached(s, viewport_idx);
        return;
    }
    s = (SurfaceWrap *)surface_get(3, 0);
    tile_pitch = s->pitch;
    tile_pitch_x32 = tile_pitch << 5;
    if (section_surfaces_loaded)
        tile_cache_free();
    if (mmx_on && flag_453b58)
        layers_draw_mmx(s);
    else
        layers_draw_soft(s);
}

/* 0x412df0: populate visible tile-section grid for all 8 layers from scroll offsets */
void layer_sections_collect(void)
{
    int i, r, c;

    for (i = 0; i < 8; i++) {
        int col0 = layer_scrollx[i] >> 23;
        int row = layer_scrolly[i] >> 21;

        layer_offx[i] = -((layer_scrollx[i] >> 16) & 0x7f);
        layer_offy[i] = -((layer_scrolly[i] >> 16) & 0x1f);
        if (layer_vis[i]) {
            if (layer_flag[i]) {
                int h = layer_h[i];
                int t = row;
                while (t < 0)
                    t += h;
                row = t % h;
            }
            for (r = 0; r < vp_rows + 1; r++) {
                int col = col0;
                int *dst = layer_grid[i][r];
                if (layer_tilex[i]) {
                    int w = layer_w[i];
                    int t = col;
                    while (t < 0)
                        t += w;
                    col = t % w;
                }
                for (c = 0; c < vp_cols; c++) {
                    if ((unsigned int)col < (unsigned int)layer_w[i] &&
                        (unsigned int)row < (unsigned int)layer_h[i])
                        *dst = layer_map[i][row][col];
                    else
                        *dst = 0;
                    dst++;
                    col++;
                    if (layer_tilex[i] && col == layer_w[i])
                        col = 0;
                }
                row++;
                if (layer_flag[i] && row == layer_h[i])
                    row = 0;
            }
        }
    }
}

/* 0x410be0: render 8x8 textured background layer into 256x256 buffer tex_bg */
void texture_background_draw(void)
{
    int layer;

    for (layer = 0; layer < 8; layer++) {
        if (layer_tex_flag[layer]) {
            int row;
            for (row = 0; row < 8; row++) {
                int col;
                for (col = 0; col < 8; col++) {
                    unsigned char *dst = &tex_bg[row][col * 32];
                    unsigned short tile = layer_words[layer_map[layer][row][col >> 2] * 4 + (col & 3)];
                    unsigned char *src = tile_gfx[tile];
                    int y;
                    for (y = 0; y < 32; y++) {
                        memcpy(dst, src, 32);
                        src += 32;
                        dst += 256;
                    }
                }
            }
            {
                int i;
                for (i = 0; i < 65536; i += 4)
                    *(unsigned int *)(&tex_bg[0][0] + i) &= 0x7f7f7f7f;
            }
        }
    }
}

/* 0x414f80: copy the 8 layers' settings from the level header into the renderer's tables and clear its state
 *
 * SPECULATIVE: the test on i; it leaves no code, but without it the compiler steps a pointer through layer_w */
void layers_setup(void)
{
    int i = 0;
    int k;

    memset(layer_grid, 0xff, sizeof(layer_grid));
    memcpy(layer_speed_y, lvl_layers.speed_y, 32);
    memcpy(layer_speed_x, lvl_layers.speed_x, 32);
    memcpy(layer_452708, lvl_layers.field_b0, 8);
    memcpy(layer_452718, lvl_layers.field_90, 32);
    memcpy(layer_452740, lvl_layers.field_20, 8);
    memcpy(layer_vis, lvl_layers.visible, 8);
    memcpy(layer_h, lvl_layers.height, 32);
    memset(layer_map, 0, 32);
    memset(layer_map_data, 0, 32);
    memset(layer_scrolly, 0, 32);
    memset(layer_scrollx, 0, 32);
    while (i < 8) {
        unsigned int w;

        if (i)
            k = i;
        else
            k = 0;
        w = lvl_layers.width[k];
        layer_tilex[k] = lvl_layers.flags[k].tile_x;
        layer_flag[k] = lvl_layers.flags[k].flag_1;
        layer_452700[k] = lvl_layers.flags[k].flag_2;
        layer_tex_flag[k] = lvl_layers.flags[k].textured;
        layer_470f68[k] = lvl_layers.flags[k].flag_4;
        layer_tw[k] = w;
        layer_w[k] = (w + 3) >> 2;
        i++;
    }
}

/* 0x4150c0: build one 32-bit strip of all tiles of type 4 and up and hand it to 0x41c040 */
void tile_strip_upload(void)
{
    unsigned int i;
    int n = 0;
    int k;
    int stride;
    unsigned int *buf;

    for (i = 0; i < tile_count; i++)
        if (tile_types[i & 0x3ff] >= 4)
            n++;
    if (n == 0) {
        tile_strip_set(0, 0);
        return;
    }
    buf = (unsigned int *)pool_begin(0, n << 12);
    stride = n * 32;
    k = 0;
    for (i = 0; i < tile_count; i++) {
        if (tile_types[i & 0x3ff] >= 4) {
            unsigned int y;
            for (y = 0; y < 32; y++) {
                unsigned int x;
                for (x = 0; x < 32; x++)
                    buf[k * 32 + x + y * stride] = *(unsigned int *)&game_palette[tile_gfx[i][x + y * 32]];
            }
            k++;
        }
    }
    for (i = 0; i < (unsigned int)k * 1024; i++) {
        buf[i] = ((buf[i] & 0xff) << 16) + (buf[i] & 0xff00) + ((buf[i] >> 16) & 0xff);
    }
    tile_strip_set((int)buf, k * 32);
}

/* 0x414e50: point each animated tile at the frame of this moment */
void animated_tiles_update(void)
{
    unsigned int now = time_ms();
    unsigned int i;
    int t = level_info.anim_first;

    for (i = 0; i < level_info.anim_count; t++, i++) {
        unsigned int k = level_info.anim[i].fps * now / 1000 % level_info.anim[i].count;
        unsigned int s = (*(unsigned short **)level_info.anim[i].frames)[k];

        anim_tile_now[i] = s;
        level_info.tile_type[t] = level_info.tile_type[s];
        tset_info.gfx[t] = tset_info.gfx[s];
        tset_info.gfx[t | 0x400] = tset_info.gfx[s | 0x400];
        tset_info.alt[t] = tset_info.alt[s];
        tset_info.alt[t | 0x400] = tset_info.alt[s | 0x400];
        tset_info.mask[t] = tset_info.mask[s];
        tset_info.mask[t | 0x400] = tset_info.mask[s | 0x400];
        tset_info.flag[t] = tset_info.flag[s];
    }
}

/* 0x415710: give cache entry n a free slot, taking back those of the oldest entries when none is left */
void __fastcall tile_cache_take_slot(int n)
{
    TileCache1c *e = &section_cache.tbl[n];

    if (section_cache.free_count == 0) {
        unsigned int old = cache_tick - 4000;
        unsigned char found = 0;
        do {
            int i;
            for (i = 0; i < section_cache.count; i++) {
                if (section_cache.tbl[i].slot_b != -1 && section_cache.tbl[i].timestamp <= old) {
                    found = 1;
                    section_cache.free_slots[section_cache.free_count].slot_b = section_cache.tbl[i].slot_b;
                    section_cache.free_slots[section_cache.free_count].slot_a = section_cache.tbl[i].slot_a;
                    section_cache.tbl[i].slot_a = 0;
                    section_cache.tbl[i].slot_b = -1;
                    section_cache.free_count++;
                }
            }
            old += 750;
        } while (!found);
    }
    section_cache.free_count--;
    e->slot_b = section_cache.free_slots[section_cache.free_count].slot_b;
    e->slot_a = section_cache.free_slots[section_cache.free_count].slot_a;
    e->timestamp = cache_tick;
    e->flag_18 = 0;
    e->field_0c = -1;
    memset(e, -1, 8);
    tile_cache_update(n, 0xf);
}

/* 0x4104c0: load a tileset of len bytes: palette, tile pictures, masks; 0 or an error */
int tileset_load(File *f, int len)
{
    int *gfx = tset_info.gfx;
    int *alt = tset_info.alt;
    int *mask = tset_info.mask;
    TsetHdr hdr;
    unsigned int i;
    int gfx_buf, alt_buf, mask_buf, err;

    file_read(f, &hdr, sizeof(hdr));
    if (memcmp(hdr.magic, tset_magic, 8) != 0)
        return -3;
    if (hdr.file_len != len)
        return -5;
    if (hdr.crc != file_crc32(f, len - sizeof(hdr)))
        return -6;
    err = file_read_packed(f, &tset_info, 0x6c04, hdr.info_comp);
    if (err)
        return err;
    gfx_buf = ((int)pool_alloc(0, hdr.gfx_len + 32) + 31) & ~31;
    alt_buf = ((int)pool_alloc(0, hdr.alt_len + 32) + 31) & ~31;
    mask_buf = ((int)pool_alloc(0, hdr.mask_len + 32) + 31) & ~31;
    err = file_read_packed(f, (void *)gfx_buf, hdr.gfx_len, hdr.gfx_comp);
    if (err)
        return err;
    err = file_read_packed(f, (void *)alt_buf, hdr.alt_len, hdr.alt_comp);
    if (err)
        return err;
    err = file_read_packed(f, (void *)mask_buf, hdr.mask_len, hdr.mask_comp);
    if (err)
        return err;
    fast_memcpy(game_palette, tset_info.pal, 0x400);
    for (i = 0; i < tset_info.count; i++)
        *gfx++ += gfx_buf;
    for (i = 0; i < tset_info.count; i++)
        *alt++ += alt_buf;
    for (i = 0; i < 0x800; i++)
        *mask++ += mask_buf;
    return 0;
}

/* 0x411960: draw the four tiles of a layer word, clipped at the top (yclip -1) or bottom (1), left (xclip -1) or right (1) */
void tile_block_draw(int *word, int *masks, char *dst, int yclip, int yoff, int xclip, int xoff, int x)
{
    unsigned short *cell;
    int i;

    if (*word == 0)
        return;
    cell = &layer_words[*word * 4];
    for (i = 0; i < 4; i++, dst += 32, cell++, masks++) {
        if (xclip != 0 && x >= layer_view_w)
            return;
        if (xclip != 0 && x <= -32) {
            xoff -= 32;
            x += 32;
            continue;
        }
        {
            int mask = *masks;
            if (mask) {
                int tile = *cell;
                if (tile) {
                    if (tile_types[tile & 0x3ff] == 1 && hw_accel == 0) {
                        tile_draw_translucent(dst, yclip, yoff, xclip, xoff, x, tile);
                    } else if (xclip == 0 || (xclip == -1 && xoff <= 0) || (xclip == 1 && xoff >= 32)) {
                        if (yclip == -1)
                            tile_draw_clip_top(yoff, tile, dst, mask);
                        else if (yclip == 0)
                            tile_draw(tile, dst, mask);
                        else if (yclip == 1)
                            tile_draw_clip_bottom(yoff, tile, dst, mask);
                    } else if (xclip == -1) {
                        if (yclip == -1)
                            tile_draw_clip_left(yoff, 32 - yoff, xoff, tile, dst, mask);
                        else if (yclip == 0)
                            tile_draw_clip_left(0, 32, xoff, tile, dst, mask);
                        else if (yclip == 1)
                            tile_draw_clip_left(0, yoff, xoff, tile, dst, mask);
                    } else if (xclip == 1) {
                        if (yclip == -1)
                            tile_draw_clip_right(yoff, 32 - yoff, xoff, tile, dst, mask);
                        else if (yclip == 0)
                            tile_draw_clip_right(0, 32, xoff, tile, dst, mask);
                        else if (yclip == 1)
                            tile_draw_clip_right(0, yoff, xoff, tile, dst, mask);
                    }
                }
            }
        }
        if (xclip != 0) {
            xoff -= 32;
            x += 32;
        }
    }
}

/* 0x415840: bring the four tiles of cache entry n up to date in its surface */
void __fastcall tile_cache_update(int n, int mask)
{
    TileCache1c *e = &section_cache.tbl[n];
    unsigned char *dst;
    int i, bit;

    if (e->slot_b == -1)
        return;
    surface_lock((void *)e->slot_a);
    dst = (unsigned char *)((SurfaceWrap *)e->slot_a)->pixels + ((SurfaceWrap *)e->slot_a)->pitch * e->slot_b;
    for (i = 0, bit = 1; i < 4; i++, bit += bit) {
        unsigned short tile = layer_words[n * 4 + i];
        unsigned char *d = dst + (i << (pixel_shift + 5));
        if (!(mask & !bit)) {
            unsigned short t = tile & 0xfbff;
            int flip = tile & 0x400;
            if (t >= level_info.anim_first) {
                tile = anim_tile_now[t - level_info.anim_first] | flip;
                e->field_0c = cache_tick;
                e->flag_18 |= bit;
            }
            if (((unsigned short *)e)[i] != tile) {
                unsigned char *p;
                int x, y;
                ((unsigned short *)e)[i] = tile;
                cache_work++;
                if (tile_flag[t])
                    e->pad[0] |= bit;
                else
                    e->pad[0] &= ~bit;
                p = (unsigned char *)tile_gfx[t];
                if (p && t) {
                    if (flip) {
                        d += 31;
                        for (y = 0; y < 32; y++) {
                            for (x = 0; x < 32; x++)
                                *d-- = *p++;
                            d += ((SurfaceWrap *)e->slot_a)->pitch + 32;
                        }
                    } else {
                        for (y = 0; y < 32; y++) {
                            memcpy(d, p, 32);
                            p += 32;
                            d += ((SurfaceWrap *)e->slot_a)->pitch;
                        }
                    }
                } else {
                    for (y = 0; y < 32; y++) {
                        memset(d, 0, 32);
                        d += ((SurfaceWrap *)e->slot_a)->pitch;
                    }
                }
            }
        }
    }
    e->pad[1] = e->pad[0] == 15 ? 1 : 2;
    surface_unlock((void *)e->slot_a);
}

/* 0x4115a0: draw all layers into s in software, last one first, and after each the sprites that lie on it
 *
 * layers_draw_mmx (tiles_mmx.c) is the same text with an emms; its frame pointer made the order of the statements visible */
void layers_draw_soft(SurfaceWrap *s)
{
    char *d, *dst;
    int x, y, i, n;
    int *word, *mask;

    for (i = 7; i >= 0;) {
        word = layer_grid[i][0];
        mask = layer_masks[i][0];
        dst = (char *)s->pixels + (layer_offy[i] + vp_rect.top) * tile_pitch + layer_offx[i] + vp_rect.left;
        if (layer_vis[i]) {
            if (layer_tex_flag[i] && textured_background) {
                layer_draw_floor(7, vp_cur);
            } else {
                y = layer_offy[i];
                if (y < 0) {
                    int *w, *m, yo;
                    m = mask;
                    w = word;
                    yo = -y;
                    x = layer_offx[i];
                    if (y > -32) {
                        d = dst + yo * tile_pitch;
                        if (x < 0) {
                            tile_block_draw(w, m, d, -1, yo, -1, -x, x);
                            x += 128;
                            w++;
                            m += 4;
                            d += 128;
                        }
                        while (x <= vp_w_m128) {
                            tile_block_draw(w, m, d, -1, yo, 0, 0, 0);
                            x += 128;
                            w++;
                            m += 4;
                            d += 128;
                        }
                        if (x < layer_view_w)
                            tile_block_draw(w, m, d, -1, yo, 1, layer_view_w - x, x);
                    }
                    dst += tile_pitch_x32;
                    word += 8;
                    mask += 32;
                    y += 32;
                }
                while (y <= vp_h_m32) {
                    int *w, *m;
                    d = dst;
                    m = mask;
                    w = word;
                    x = layer_offx[i];
                    if (x < 0) {
                        tile_block_draw(w, m, d, 0, 0, -1, -x, x);
                        x += 128;
                        w++;
                        m += 4;
                        d += 128;
                    }
                    while (x <= vp_w_m128) {
                        tile_block_draw(w, m, d, 0, 0, 0, 0, 0);
                        x += 128;
                        w++;
                        m += 4;
                        d += 128;
                    }
                    if (x < layer_view_w)
                        tile_block_draw(w, m, d, 0, 0, 1, layer_view_w - x, x);
                    dst += tile_pitch_x32;
                    word += 8;
                    mask += 32;
                    y += 32;
                }
                if (y < layer_view_h) {
                    int *w, *m, yo;
                    w = word;
                    m = mask;
                    d = dst;
                    x = layer_offx[i];
                    yo = layer_view_h - y;
                    if (x < 0) {
                        tile_block_draw(w, m, d, 1, yo, -1, -x, x);
                        x += 128;
                        w++;
                        m += 4;
                        d += 128;
                    }
                    while (x <= vp_w_m128) {
                        tile_block_draw(w, m, d, 1, yo, 0, 0, 0);
                        w++;
                        x += 128;
                        m += 4;
                        d += 128;
                    }
                    if (x < layer_view_w)
                        tile_block_draw(w, m, d, 1, yo, 1, layer_view_w - x, x);
                }
            }
        }
        n = i--;
        sprite_queue_draw(n, vp_cur);
    }
}

/* 0x410410: open and load .j2t tileset file */
int tileset_open(char *path)
{
    File *f;

    if (strrchr(path, '.') && strrchr(path, '.') > strrchr(path, '\\'))
        *strrchr(path, '.') = '\0';
    strcat(path, ".j2t");
    f = file_open_read(path);
    if (!f)
        return -1;
    tileset_load(f, file_size(f));
    file_close(f);
    return 0;
}

/* 0x415230: draw the 8 layers, back to front, from the tile cache surfaces, with the objects of each layer after it */
void __fastcall layers_draw_cached(SurfaceWrap *s, int player)
{
    int i, x, y;
    int w;
    int neg;

    view_lock_offset = screen_pixels - (int)s->pixels;
    surface_unlock(s);
    screen_pixels = 0;
    screen_pitch = 0;
    cache_tick = time_ms();
    for (i = 7; i >= 0; i--) {
        int *mline = layer_masks[i][0];
        int *line = layer_grid[i][0];

        if (layer_vis[i]) {
            if (layer_tex_flag[i] && textured_background) {
                surface_lock(s);
                screen_pixels = view_lock_offset + (int)s->pixels;
                screen_pitch = s->pitch;
                layer_draw_floor(7, player);
                view_lock_offset = screen_pixels - (int)s->pixels;
                surface_unlock(s);
                screen_pixels = 0;
                screen_pitch = 0;
            } else {
                for (y = layer_offy[i]; y < layer_view_h; y += 32, line += 8, mline += 32) {
                    int *grid = line;
                    int col = 0;
                    int *mask = mline;
                    unsigned char part = (unsigned int)y >= (unsigned int)vp_h_m32;

                    for (x = layer_offx[i]; x <= layer_view_w; x += 128, col += 4) {
                        int k = *grid++;

                        if (k && (mask[col] || mask[col + 1] || mask[col + 2] || mask[col + 3])) {
                            TileCache1c *e = &section_cache.tbl[k];

                            if (e->slot_a == 0) {
                                cache_miss++;
                                tile_cache_take_slot(k);
                                e = &section_cache.tbl[k];
                            } else {
                                if (*(char *)&((SurfaceWrap *)e->slot_a)->pad_38) {
                                    tile_cache_free();
                                    tile_cache_create();
                                }
                                cache_hit++;
                            }
                            e->timestamp = cache_tick;
                            if (cache_tick > (unsigned int)e->field_0c)
                                tile_cache_update(k, e->flag_18);
                            if (!part && (unsigned int)x < (unsigned int)vp_w_m128) {
                                RECT dr;

                                dr.left = vp_rect.left + x;
                                dr.top = vp_rect.top + y;
                                dr.right = dr.left + 128;
                                dr.bottom = dr.top + 32;
                                tile_src.top = e->slot_b;
                                tile_src.bottom = e->slot_b + 32;
                                blt_in(s, &dr, (SurfaceWrap *)e->slot_a, &tile_src, e->pad[1], 0);
                            } else {
                                RECT sr, dr;
                                int l, t, r, bt;

                                sr.left = 0;
                                sr.top = e->slot_b;
                                sr.right = 128;
                                sr.bottom = e->slot_b + 32;
                                l = x;
                                t = y;
                                neg = l < 0;
                                w = -128;
                                r = l - w;
                                bt = t + 32;
                                if (neg) {
                                    sr.left = -x;
                                    l = 0;
                                }
                                if (t < 0) {
                                    sr.top -= t;
                                    t = 0;
                                }
                                if (r > layer_view_w) {
                                    sr.right += layer_view_w - r;
                                    r = layer_view_w;
                                }
                                if (bt > layer_view_h) {
                                    sr.bottom += screen_height - bt;
                                    bt = screen_height;
                                }
                                if (l < r && t < bt) {

                                    dr.top = t + vp_rect.top;
                                    dr.bottom = bt + vp_rect.top;
                                    dr.left = l + vp_rect.left;
                                    dr.right = r + vp_rect.left;
                                    blt_in(s, &dr, (SurfaceWrap *)e->slot_a, &sr, e->pad[1], 0);
                                }
                            }
                        }
                    }
                }
            }
        }
        surface_lock(s);
        screen_pixels = view_lock_offset + (int)s->pixels;
        screen_pitch = s->pitch;
        sprite_queue_draw(i, player);
        view_lock_offset = screen_pixels - (int)s->pixels;
        surface_unlock(s);
        screen_pixels = 0;
        screen_pitch = 0;
    }
    surface_lock(s);
    screen_pixels = view_lock_offset + (int)s->pixels;
    screen_pitch = s->pitch;
}

/* 0x415cb0: draw one 16x16 quarter of a tile (part: 1 right, 2 lower), clipped to the view */
void __fastcall tile_draw_quarter(int x, int y, int tile, int part)
{
    SurfaceWrap *screen = 0;
    RECT quarter, dst;
    RECT *src;

    quarter.left = 0;
    quarter.top = 0;
    quarter.right = 16;
    quarter.bottom = 16;
    src = &quarter;
    if (tile_cache_on && hw_accel && byte_45488d == 1) {
        screen = (SurfaceWrap *)surface_get(1, 1);
        surface_unlock(screen);
        src = tile_cache_get_tile(tile);
    }
    if (part & 1)
        src->left += 16;
    if (part & 2)
        src->top += 16;
    src->right = src->left + 16;
    src->bottom = src->top + 16;
    dst.left = x;
    dst.top = y;
    dst.right = x + 16;
    dst.bottom = y + 16;
    if (dst.left < 0) {
        src->left -= dst.left;
        dst.left = 0;
    }
    if (dst.top < 0) {
        src->top -= dst.top;
        dst.top = 0;
    }
    if (dst.right > layer_view_w) {
        src->right += layer_view_w - dst.right;
        dst.right = layer_view_w;
    }
    if (dst.bottom > layer_view_h) {
        src->bottom += layer_view_h - dst.bottom;
        dst.bottom = layer_view_h;
    }
    if (tile_cache_on && hw_accel && byte_45488d == 1) {
        if (dst.left < dst.right && dst.top < dst.bottom) {
            BltArgs blt;

            dst.left += vp_rect.left;
            dst.right += vp_rect.left;
            dst.top += vp_rect.top;
            dst.bottom += vp_rect.top;
            blt.dst = screen;
            blt.dst_rect = &dst;
            blt.src = (SurfaceWrap *)tile_cache_surface;
            blt.src_rect = src;
            blt.field_10 = 2;
            blt.field_14 = 0;
            if (video_system == 5)
                ((void (__fastcall *)(BltArgs *))blt_colorkey)(&blt);
            else
                display_blit(&blt);
        }
        surface_lock(screen);
    } else {
        int w = dst.right - dst.left;
        int h = dst.bottom - dst.top;
        unsigned char solid = tile_flag[tile];

        if (w > 0 && h > 0) {
            unsigned char *d = (unsigned char *)(dst.top * screen_pitch + dst.left + screen_pixels);
            unsigned char *s = tile_gfx[tile] + src->top * 32 + src->left;

            if (solid) {
                if (w == 16) {
                    __asm {
                        mov edx, h
                        mov edi, d
                        mov ecx, screen_pitch
                        mov esi, s
                    row16:
                        mov eax, [esi]
                        mov ebx, [esi + 4]
                        mov [edi], eax
                        mov [edi + 4], ebx
                        mov eax, [esi + 8]
                        mov ebx, [esi + 12]
                        mov [edi + 8], eax
                        mov [edi + 12], ebx
                        add edi, ecx
                        add esi, 32
                        dec edx
                        jne row16
                    }
                } else {
                    __asm {
                        mov edx, h
                        mov edi, d
                        mov ebx, screen_pitch
                        mov esi, s
                    row:
                        mov ecx, w
                        lea eax, [edi + ebx]
                        rep movsb
                        mov esi, s
                        mov edi, eax
                        add esi, 32
                        dec edx
                        mov s, esi
                        jne row
                    }
                }
            } else {
                while (h-- > 0) {
                    unsigned char *dn = d + screen_pitch;
                    unsigned char *sn = s + 32;
                    int i;

                    for (i = 0; i < w; i++, s++, d++)
                        if (*s)
                            *d = *s;
                    d = dn;
                    s = sn;
                }
            }
        }
    }
}

/* 0x40c9d0: draw layer 'layer' as a plane seen in perspective (the 8 bit background texture), two screen rows and two pixels at a
 * time; tile rows and columns without a mask bit are skipped. The jumps from __asm to C labels turn the optimizer off */
int layer_draw_persp(int layer, int unused)
{
    int trow;
    int wy;
    int height2;
    int ybase;
    int top;
    int sy;
    int cols;
    int sx;
    char *dst;
    int t;
    int pitch32;

    dst = (char *)screen_pixels;
    pitch32 = screen_pitch * 32;
    trow = 0;
    t = game_ticks << 16;
    sx = layer_scrollx[4] + fixmul(t, lvl_layers.autox[layer]);
    ybase = layer_scrolly[4] + fixmul(t, lvl_layers.autoy[layer]);
    height2 = layer_view_h / 2;
    top = -height2;
    cols = (layer_view_w + 31) >> 5;
    persp_shade_build();
    sy = 0;
    wy = top;
    while (sy < layer_view_h) {
        char *p_e;
        int ady;
        int zoom;
        int yend;
        unsigned int m;
        int du;
        int *mask;
        int i;
        int v;
        int tex_x;
        int dx32;
        int count;
        unsigned int bits;
        int light;

        mask = layer_masks[layer][trow];
        trow = trow + 1;
        yend = sy + 32;
        for (i = cols - 1; i >= 0; i--) {
            if (mask[i])
                goto draw_rows;
        }
        sy = yend;
        wy += 32;
        dst += pitch32;
        continue;
draw_rows:
        for (; sy < yend; sy += 2, wy += 2, dst += screen_pitch * 2) {
            unsigned char color1;
            unsigned char color0;
            unsigned char between;
            int n;
            unsigned int org1;
            unsigned int org0;
            unsigned int mix1;
            unsigned int blend0;
            unsigned char pix[20];
            int dbl;
            int prev_v;
            int j;
            char *p2;
            int whole;
            int sum;
            int dtab[16];

            m = 0;
            for (i = cols - 1; i >= 0; i--) {
                m += m;
                if (mask[i] & 0xc0000000)
                    m++;
                mask[i] <<= 2;
            }
            ady = abs(wy);
            zoom = 0x3c0000 / (ady + 8);
            light = persp_shade[sy] >> 1;
            __asm {
                mov edi, layer_view_w
                mov esi, sx
                shr edi, 1
                mov ecx, wy
                imul edi, zoom
                imul ecx, zoom
                shl ecx, 5
                sub esi, edi
                mov tex_x, esi
                add ecx, ybase
                mov v, ecx
                mov eax, zoom
                mov ebx, eax
                shl ebx, 5
                mov du, eax
                mov dx32, ebx
            }
            bits = m;
            count = layer_view_w;
            p_e = dst;
            p2 = dst + screen_pitch;
            prev_v = 0;
            dbl = du << 1;
            sum = dbl + 0x8000;
            for (i = 0; i < 16; i++) {
                whole = sum >> 16;
                sum += dbl;
                dtab[i] = whole - prev_v;
                prev_v = whole;
            }
            __asm {
        next:
                mov edi, tex_x
                mov eax, bits
                shr eax, 1
                mov ebx, dx32
                mov bits, eax
                jb draw
                add edi, ebx
                mov eax, p_e
                mov ebx, p2
                mov tex_x, edi
                add eax, 0x20
                mov ecx, count
                add ebx, 0x20
                mov p_e, eax
                sub ecx, 0x20
                mov p2, ebx
                mov count, ecx
                jg next
                jmp done
        draw:
                mov esi, v
                shr edi, 0x10
                xor eax, eax
                shr esi, 8
                mov ah, byte ptr light
                and esi, 0xff00
                and edi, 0xff
                add esi, offset tex_bg
                xor edx, edx
                xor ebx, ebx
                mov dl, byte ptr [edi + esi]
                add edi, dtab
                mov bl, byte ptr [eax + edx + shade_tables]
                and edi, 0xff
                xor edx, edx
                xor ecx, ecx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[4]
                and edi, 0xff
                mov ch, byte ptr [eax + edx + shade_tables]
                or ebx, ecx
                xor edx, edx
                shl ebx, 0x10
                mov dl, byte ptr [edi + esi]
                add edi, dtab[8]
                xor ecx, ecx
                and edi, 0xff
                mov cl, byte ptr [eax + edx + shade_tables]
                or ebx, ecx
                xor edx, edx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[12]
                and edi, 0xff
                xor ecx, ecx
                mov ch, byte ptr [eax + edx + shade_tables]
                xor edx, edx
                or ebx, ecx
                mov dl, byte ptr [edi + esi]
                rol ebx, 0x10
                add edi, dtab[16]
                mov dword ptr pix, ebx
                and edi, 0xff
                xor ecx, ecx
                xor ebx, ebx
                mov cl, byte ptr [eax + edx + shade_tables]
                xor edx, edx
                or ebx, ecx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[20]
                xor ecx, ecx
                and edi, 0xff
                mov ch, byte ptr [eax + edx + shade_tables]
                xor edx, edx
                or ebx, ecx
                mov dl, byte ptr [edi + esi]
                shl ebx, 0x10
                add edi, dtab[24]
                xor ecx, ecx
                and edi, 0xff
                mov cl, byte ptr [eax + edx + shade_tables]
                xor edx, edx
                or ebx, ecx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[28]
                xor ecx, ecx
                mov ch, byte ptr [eax + edx + shade_tables]
                and edi, 0xff
                or ebx, ecx
                rol ebx, 0x10
                mov dword ptr pix[4], ebx
                xor edx, edx
                xor ebx, ebx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[32]
                xor ecx, ecx
                and edi, 0xff
                mov cl, byte ptr [eax + edx + shade_tables]
                or ebx, ecx
                xor edx, edx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[36]
                and edi, 0xff
                xor ecx, ecx
                mov ch, byte ptr [eax + edx + shade_tables]
                or ebx, ecx
                shl ebx, 0x10
                xor edx, edx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[40]
                and edi, 0xff
                xor ecx, ecx
                mov cl, byte ptr [eax + edx + shade_tables]
                xor edx, edx
                or ebx, ecx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[44]
                xor ecx, ecx
                and edi, 0xff
                mov ch, byte ptr [eax + edx + shade_tables]
                or ebx, ecx
                rol ebx, 0x10
                mov dword ptr pix[8], ebx
                xor edx, edx
                xor ebx, ebx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[48]
                xor ecx, ecx
                and edi, 0xff
                mov cl, byte ptr [eax + edx + shade_tables]
                or ebx, ecx
                xor edx, edx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[52]
                and edi, 0xff
                xor ecx, ecx
                mov ch, byte ptr [eax + edx + shade_tables]
                or ebx, ecx
                xor edx, edx
                shl ebx, 0x10
                mov dl, byte ptr [edi + esi]
                add edi, dtab[56]
                xor ecx, ecx
                and edi, 0xff
                mov cl, byte ptr [eax + edx + shade_tables]
                or ebx, ecx
                xor edx, edx
                mov dl, byte ptr [edi + esi]
                add edi, dtab[60]
                and edi, 0xff
                xor ecx, ecx
                mov ch, byte ptr [eax + edx + shade_tables]
                or ebx, ecx
                rol ebx, 0x10
                xor edx, edx
                mov dword ptr pix[12], ebx
                mov dl, byte ptr [edi + esi]
                mov bl, byte ptr [eax + edx + shade_tables]
                mov byte ptr pix[16], bl
                cmp count, 0x20
                jl clipped
                mov edi, p_e
                mov esi, p2
                mov eax, dword ptr pix
                mov ebx, dword ptr pix[4]
                mov ecx, dword ptr pix[1]
                mov edx, dword ptr pix[5]
                add ecx, eax
                add edx, ebx
                shr ecx, 1
                or eax, 0x80808080
                shr edx, 1
                or ebx, 0x80808080
                or ecx, 0x80808080
                mov org0, eax
                or edx, 0x80808080
                mov org1, ebx
                mov blend0, ecx
                mov mix1, edx
                mov al, byte ptr org0[1]
                mov cl, byte ptr org1[1]
                mov ah, byte ptr blend0[1]
                mov ch, byte ptr mix1[1]
                shl eax, 0x10
                mov bl, byte ptr org0[3]
                shl ecx, 0x10
                mov dl, byte ptr org1[3]
                mov cl, byte ptr org1
                mov bh, byte ptr blend0[3]
                shl ebx, 0x10
                mov dh, byte ptr mix1[3]
                shl edx, 0x10
                mov bl, byte ptr org0[2]
                mov ch, byte ptr mix1
                mov bh, byte ptr blend0[2]
                mov al, byte ptr org0
                mov dl, byte ptr org1[2]
                mov ah, byte ptr blend0
                mov dh, byte ptr mix1[2]
                mov dword ptr [edi + 8], ecx
                mov dword ptr [edi + 4], ebx
                mov dword ptr [edi], eax
                mov dword ptr [edi + 0xc], edx
                add eax, 0x10001
                add ebx, 0x10001
                add ecx, 0x10001
                add edx, 0x10001
                sub eax, 0x1000100
                sub ebx, 0x1000100
                sub ecx, 0x1000100
                sub edx, 0x1000100
                mov dword ptr [esi], eax
                mov dword ptr [esi + 4], ebx
                mov dword ptr [esi + 8], ecx
                mov dword ptr [esi + 0xc], edx
                mov eax, dword ptr pix[8]
                mov ebx, dword ptr pix[12]
                mov ecx, dword ptr pix[9]
                mov edx, dword ptr pix[13]
                add ecx, eax
                add edx, ebx
                shr ecx, 1
                or eax, 0x80808080
                shr edx, 1
                or ebx, 0x80808080
                or ecx, 0x80808080
                mov org0, eax
                or edx, 0x80808080
                mov org1, ebx
                mov blend0, ecx
                mov mix1, edx
                mov al, byte ptr org0[1]
                mov cl, byte ptr org1[1]
                mov ah, byte ptr blend0[1]
                mov ch, byte ptr mix1[1]
                shl eax, 0x10
                mov bl, byte ptr org0[3]
                shl ecx, 0x10
                mov dl, byte ptr org1[3]
                mov cl, byte ptr org1
                mov bh, byte ptr blend0[3]
                shl ebx, 0x10
                mov dh, byte ptr mix1[3]
                shl edx, 0x10
                mov bl, byte ptr org0[2]
                mov ch, byte ptr mix1
                mov bh, byte ptr blend0[2]
                mov al, byte ptr org0
                mov dl, byte ptr org1[2]
                mov ah, byte ptr blend0
                mov dh, byte ptr mix1[2]
                mov dword ptr [edi + 0x18], ecx
                mov dword ptr [edi + 0x14], ebx
                mov dword ptr [edi + 0x10], eax
                mov dword ptr [edi + 0x1c], edx
                add eax, 0x10001
                add ebx, 0x10001
                add ecx, 0x10001
                add edx, 0x10001
                sub eax, 0x1000100
                sub ebx, 0x1000100
                sub ecx, 0x1000100
                sub edx, 0x1000100
                mov dword ptr [esi + 0x10], eax
                mov dword ptr [esi + 0x14], ebx
                mov eax, tex_x
                mov ebx, dx32
                mov dword ptr [esi + 0x18], ecx
                mov dword ptr [esi + 0x1c], edx
                mov ecx, count
                add eax, ebx
                add edi, 0x20
                add esi, 0x20
                sub ecx, 0x20
                mov tex_x, eax
                mov p_e, edi
                mov p2, esi
                mov count, ecx
                jg next
                jmp done
            }
clipped:
            n = 0;
            for (j = 0; j < 16; j += 4)
                *(unsigned int *)&pix[j] |= 0x80808080;
            for (j = 0; j < count - 1; j += 2, n++) {
                unsigned char unused_1, unused_2;

                color0 = pix[n];
                color1 = pix[n + 1];
                between = (color0 + color1) >> 1;
                p_e[j] = color0;
                p_e[j + 1] = between;
                color0++;
                p2[j] = color0;
                between--;
                p2[j + 1] = between;
            }
            tex_x += dx32;
            p_e += 32;
            p2 += 32;
            count -= 32;
done:       ;
        }
    }
}

/* 0x40da00: the light per screen row for layer_draw_persp: dark at the horizon, smoothed, the lower half a mirror of the upper */
void persp_shade_build(void)
{
    int y = layer_view_h / -2;
    int i, j, avg;

    if (persp_height == layer_view_h)
        return;
    persp_height = layer_view_h;
    for (i = 0; i < layer_view_h / 2; i++, y++)
        persp_shade[i] = light_curve_in((abs(y) << 16) / layer_view_h);
    avg = persp_shade[0];
    for (i = 0; i < layer_view_h / 2; i++) {
        int v;

        avg = (avg + persp_shade[i]) / 2;
        v = avg / 8;
        persp_shade[i] = v < 0 ? 0 : v > 63 ? 63 : v;
    }
    j = i - 1;
    for (; i < layer_view_h; i++, j--)
        persp_shade[i] = persp_shade[j];
}
