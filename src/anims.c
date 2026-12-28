/* anims.c: Sprites and animations.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "particles.h"
#include "heap.h"
#include "sound.h"
#include "menu.h"
#include "stubs.h"
#include "display.h"
#include "files.h"
#include "window.h"
#include "screen.h"
#include "player.h"
#include "dialogs.h"
#include "input.h"
#include "objects.h"
#include "behaviours.h"
#include "startup.h"
#include "netnode.h"
#include "masks.h"
#include "level.h"
#include "layers.h"
#include "events.h"
#include "anims.h"
#include "helpers.h"

/* 0x40e080: queue a sprite frame at (x, y) for a layer when it is on the screen; dir < 0 mirrors it */
void sprite_draw(int x, int y, int layer, int dir, int a, int b, int frame)
{
    Frame *f;
    int sx, sy;
    long w, h;

    if (cur_level.skip_frame || frame <= 0)
        return;
    f = &sprite_frames[frame];
    if (!f->data)
        return;
    h = f->height;
    w = f->width;
    layer_has_sprites[layer] = 1;
    sx = x / 65536 - players[0].view_x / 65536;
    sy = f->hotspot_y - players[0].view_y / 65536 + y / 65536;
    if (dir < 0) {
        sx -= f->pad_08;
        if (sx - w >= screen_width || sy >= screen_height || sx <= 0 || h + sy < 0)
            return;
    } else {
        sx += f->pad_08;
        if (sx >= screen_width || sy >= screen_height || w + sx < 0 || h + sy < 0)
            return;
    }
    if (sprite_queue_count < 256) {
        DrawEnt *e;
        if (a == 0 && (((unsigned char *)f->data)[1] & 0x80))
            a = 1;
        e = &draw_ents[sprite_queue_count++];
        e->x = sx;
        e->y = sy;
        e->layer = layer;
        e->angle = dir;
        e->mode = a;
        e->field_0f = 0;
        e->param = b;
        e->frame = frame;
    }
}

/* 0x4187f0: draw queued sprite n turned by angle / 256 of a circle and scaled by field_0a / 64
 *
 * SPECULATIVE: num_in(ex); without it the game's order of ex and is does not come out */
void sprite_draw_rotated(int n)
{
    DrawEnt *e = &draw_ents[n];
    Frame *f = &sprite_frames[e->frame];
    int a = (signed char)e->angle * 4;
    int c = sine[(a + 0x100) & 0x3ff];
    int s = sine[a & 0x3ff];
    int w = f->width - 1;
    int ex = e->x;
    int h = f->height - 1;
    int ey = e->y;
    int x0 = f->pad_08;
    int y0 = f->hotspot_y;
    int sy1;
    int sx0;
    int sy0;
    int cx0;
    int ic;
    int cy0;
    int is;
    Quad q;
    int sx1;
    int scale = (e->param << 10) / 256;
    int cx1;

    q.dx = scale * c / 256;
    q.dy = scale * s / 256;
    ic = (c << 8) / scale;
    is = (s << 8) / scale;
    sx0 = is * x0;
    cx0 = ic * x0;
    sx1 = is * (x0 + w);
    cx1 = ic * (x0 + w);
    sy0 = is * y0;
    cy0 = ic * y0;
    ic *= y0 + h;
    is *= y0 + h;
    w <<= 16;
    sy0 += ex;
    q.v[0].x = sy0 + cx0;
    sx0 = ey - sx0;
    q.v[0].y = sx0 + cy0;
    q.v[0].u = 0;
    h <<= 16;
    q.v[0].v = 0;
    q.v[1].x = sy0 + cx1;
    ey -= sx1;
    q.v[1].y = ey + cy0;
    q.v[1].u = w;
    sy1 = num_in(ex) + is;
    q.v[1].v = 0;
    q.v[2].x = sy1 + cx1;
    q.v[2].y = ey + ic;
    q.v[2].u = w;
    q.v[2].v = h;
    q.v[3].x = sy1 + cx0;
    q.v[3].y = sx0 + ic;
    q.v[3].u = 0;
    q.v[3].v = h;
    q.data = f->data;
    if (((unsigned char *)e)[0xd] & 1) {
        q.colour = 15;
        quad_draw_translucent(&q);
    } else {
        quad_draw(&q);
    }
}

/* 0x4195d0: install blitter/renderer function pointers */
void sprite_drawers_install(int bpp)
{
    drawer_plain = (void *)spr_plain;
    drawer_plain_mirror = (void *)spr_plain_mirror;
    drawer_shift = (void *)spr_shift;
    drawer_shift_mirror = (void *)spr_shift_mirror;
    drawer_translucent = (void *)spr_translucent;
    drawer_translucent_mirror = (void *)spr_translucent_mirror;
    drawer_silhouette = (void *)spr_silhouette;
    drawer_silhouette_mirror = (void *)spr_silhouette_mirror;
    drawer_tint = (void *)spr_tint;
    drawer_tint_mirror = (void *)spr_tint_mirror;
}

/* 0x40fc80: load animation set n of the library into memory pool idx (with skip: only its samples) */
int anim_set_load(int n, int idx, unsigned char skip)
{
    AnimSetHdr h;
    unsigned short *list;
    char *data;
    int i, end;

    if (!anims_file)
        anims_open();
    file_seek(anims_file, ((unsigned int *)(anims_hdr + 1))[n]);
    file_read(anims_file, &h, sizeof(h));
    if (memcmp(h.magic, "ANIM", 4))
        error_reinstall("The Animation library file '%s' is incomplete, corrupt or of an unknown version.", &anims_info);
    if (!skip) {
        anim_sets[n] = anims_loaded;
        if ((unsigned int)(h.anims + anims_loaded) >= 0x200)
            error_internal("Out of Tanimations");
        if ((unsigned int)(h.frames + frames_loaded) >= 5000)
            error_internal("Out of Tframes");
        file_read_packed(anims_file, &anims[anims_loaded], h.anims_len, h.anims_comp);
        file_read_packed(anims_file, &sprite_frames[frames_loaded], h.frames_len, h.frames_comp);
        list = pool_alloc(idx, h.frames * 2);
        for (i = 0; i < h.frames; i++)
            list[i] = frames_loaded + i;
        for (i = anims_loaded; i < anims_loaded + h.anims; i++) {
            anims[i].frames = list;
            list += anims[i].count;
        }
        data = pool_alloc(idx, h.data_len);
        file_read_packed(anims_file, data, h.data_len, h.data_comp);
        end = h.frames + frames_loaded;
        for (i = frames_loaded; i < end; i++) {
            sprite_frames[i].data = (char *)sprite_frames[i].data + (int)data;
            sprite_frames[i].pad_14 = sprite_frames[i].pad_14 == no_mask ? 0 : sprite_frames[i].pad_14 + (int)data;
        }
        frames_loaded += h.frames;
        anims_loaded += h.anims;
    } else {
        file_skip(anims_file, h.anims_comp + h.frames_comp + h.data_comp);
    }
    if (byte_44c618) {
        char *buf = mem_alloc1(h.samples_len);
        char *s = buf;
        file_read_packed(anims_file, buf, h.samples_len, h.samples_comp);
        for (i = 0; i < h.samples; i++) {
            int size = *(int *)s;
            sounds_loaded[h.first_sample + i] = music_load_file(s + 4, 1);
            s += size;
            sound_num++;
            sound_bytes += size;
        }
        mem_free1(buf);
    }
    return 0;
}

/* 0x40e210: queue a sprite for drawing on layer a */
void sprite_queue_add(int x, int y, int a, int b, int n, int c)
{
    if (!cur_level.skip_frame) {
        layer_has_sprites[a] = 1;
        if (sprite_queue_count < 256) {
            DrawEnt *e = &draw_ents[sprite_queue_count++];
            e->x = x / 65536 - players[0].view_x / 65536;
            e->y = y / 65536 - players[0].view_y / 65536;
            e->layer = a;
            e->mode = b;
            e->angle = 0;
            e->field_0f = 0;
            e->param = c;
            e->frame = n;
        }
    }
}

/* 0x40fc60 */
int anim_set_load_all(int a, int b)
{
    return anim_set_load(a, b, 0);
}

/* 0x40e3f0: draw the queued sprites that lie on this layer; on layer 3 the water, shadows and particles too */
void sprite_queue_draw(int layer, int player)
{
    int i;
    DrawEnt *e;

    if (!layer_has_sprites[layer] || !sprite_queue_count)
        return;
    if (sprite_queue_count >= 256)
        sprite_queue_count = 256;
    if (layer == 3) {
        for (i = 0; i < sprite_queue_count; i++) {
            e = &draw_ents[i];
            if (e->mode == 4) {
                water_tint(e->x, e->y, e->frame, 0);
            } else if (e->mode == 10) {
                if (MIRRORED(e))
                    BLIT(drawer_plain_mirror, e, e->y);
                else
                    BLIT(drawer_plain, e, e->y);
            }
        }
    }
    for (i = 0; i < sprite_queue_count; i++) {
        e = &draw_ents[i];
        if (e->layer != layer)
            continue;
        switch (e->mode) {
        case 0:
            if (MIRRORED(e))
                BLIT(drawer_plain_mirror, e, e->y);
            else
                BLIT(drawer_plain, e, e->y);
            break;
        case 1:
            if (MIRRORED(e))
                BLIT(drawer_translucent_mirror, e, e->y);
            else
                BLIT(drawer_translucent, e, e->y);
            break;
        case 2:
            if (MIRRORED(e))
                BLIT4(drawer_tint_mirror, e);
            else
                BLIT4(drawer_tint, e);
            break;
        case 5:
            if (MIRRORED(e))
                BLIT4(drawer_silhouette_mirror, e);
            else
                BLIT4(drawer_silhouette, e);
            break;
        case 3:
            sprite_draw_rotated(i);
            break;
        case 8: {
            int h = screen_height;
            int base = screen_pixels;
            int t = e->y + e->param;

            if (t < screen_height) {
                if (t >= 0) {
                    screen_pixels = t * screen_pitch + base;
                    screen_height -= t;
                } else {
                    t = 0;
                }
                if (MIRRORED(e))
                    BLIT(drawer_plain_mirror, e, e->y - t);
                else
                    BLIT(drawer_plain, e, e->y - t);
                screen_pixels = base;
                screen_height = h;
            }
            break;
        }
        }
    }
    if (layer == 3) {
        for (i = 0; i < sprite_queue_count; i++) {
            e = &draw_ents[i];
            if (e->mode == 9) {
                if (MIRRORED(e))
                    BLIT(drawer_plain_mirror, e, e->y);
                else
                    BLIT(drawer_plain, e, e->y);
            }
        }
        particles_draw(player);
        for (i = 0; i < sprite_queue_count; i++) {
            e = &draw_ents[i];
            if (e->mode == 4)
                water_tint(e->x, e->y, e->frame, 1);
        }
    }
}

/* 0x4100c0: reset frames, anim sets, pools, objects, slots, and window title */
void anims_reset(void)
{
    int i;
    short *p;

    tile_cache_free();
    for (i = 0; i < 5000; i++)
        sprite_frames[i].data = 0;
    memset(anim_sets, 0, 27 * sizeof(int));
    pool_free_all(0);
    pool_free_all(1);
    pool_free_all(3);
    objects = 0;
    anims[0].count = 1;
    *(unsigned char *)&anims[0].pad_2 = 1;
    p = (short *)pool_alloc(0, 2);
    anims[0].frames = (unsigned short *)p;
    *p = 0;
    sprite_frames[0].data = 0;
    anims_loaded = 1;
    frames_loaded = 1;
    slots_clear();
    tile_strip_set(0, 0);
    window_set_title(default_title);
}

/* 0x40e800: draw sprite frame with viewport culling and flip/mode dispatch */
void frame_draw(int x, int y, int dir, int mode, int frame)
{
    extern int screen_height;           /* 0x4db258 */
    Frame *fr;
    void *data;
    int w, h;

    if (frame <= 0 || frame >= 5000)
        return;
    fr = &sprite_frames[frame];
    data = fr->data;
    if (!data)
        return;
    w = fr->width;
    h = fr->height;
    y += fr->hotspot_y;
    if (dir < 0) {
        x -= fr->pad_08;
        if (x - w >= screen_width || y >= screen_height || x <= 0 || y + h < 0)
            return;
    } else {
        x += fr->pad_08;
        if (x >= screen_width || y >= screen_height || x + w < 0 || y + h < 0)
            return;
    }
    if (mode == 1) {
        if (dir < 0)
            ((void (*)(void *, int, int))drawer_translucent_mirror)(data, x, y);
        else
            ((void (*)(void *, int, int))drawer_translucent)(data, x, y);
    } else {
        if (dir < 0)
            ((void (*)(void *, int, int))drawer_plain_mirror)(data, x, y);
        else
            ((void (*)(void *, int, int))drawer_plain)(data, x, y);
    }
}

/* 0x40ff60: open and validate Anims.j2a animation library header and CRC */
int anims_open(void)
{
    AnimsHdr hdr;
    unsigned int payload_len = anims_info.size - 0x1c;

    log_printf("Reading animation library");
    anims_file = file_open_read(anims_info.name);
    if (!anims_file)
        error_reinstall("Could not find the Animation library file '%s'.", anims_info.name);
    file_read(anims_file, &hdr, 12);
    idle();
    if (memcmp(hdr.magic, "ALIB\x00\xba\xbe\x00", 8) != 0)
        return -3;
    anims_hdr = (AnimsHdr *)mem_alloc1(hdr.hdr_size);
    file_read(anims_file, (char *)anims_hdr + 12, hdr.hdr_size - 12);
    file_seek(anims_file, 0x1c);
    if (anims_hdr->version != 0x200 ||
        anims_hdr->file_len != (unsigned int)file_size(anims_file) ||
        anims_hdr->field_0e != 8 ||
        anims_hdr->field_0f != 0x18 ||
        anims_hdr->field_18 != 0x1b ||
        anims_hdr->file_len != anims_info.size ||
        anims_hdr->crc != anims_info.crc ||
        (unsigned int)file_size(anims_file) != anims_info.size ||
        (flag_453bc8 && file_crc32(anims_file, payload_len) != anims_info.crc)) {
        error_reinstall("The Animation library file '%s' is incomplete, corrupt or of an unknown version.", anims_info.name);
    }
    return 0;
}
