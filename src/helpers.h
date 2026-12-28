/* helpers.h: macros and the small functions that the compiler puts inside their callers. After all other headers. */

#define joy_devs ((JoyDev *)&dword_4daba0)
/* restore DirectDraw surface x (IDirectDrawSurface IsLost, Restore) and mark it as lost */
#define SURF_RESTORE(x, check) \
    { \
        SurfaceWrap *q = x; \
        if ((x)->kind == 5) { \
            void *dd = (x)->ddsurf; \
            if (((int (__stdcall **)(void *))(*(void ***)dd))[24](dd)) { \
                *(char *)&q->pad_38 = 1; \
                check(((int (__stdcall **)(void *))(*(void ***)dd))[27](dd)); \
            } \
        } \
    }
#define SEG16(x, y) (((unsigned short *)(p + (y) * screen_pitch))[x] = 0xffff)
#define SEG8(x, y) (p[(y) * screen_pitch + (x)] = 15)
#define BLIT(fn, e, y) ((void (*)(void *, int, int))fn)(sprite_frames[(e)->frame].data, (e)->x, y)
#define BLIT4(fn, e) ((void (*)(void *, int, int, int))fn)(sprite_frames[(e)->frame].data, (e)->x, (e)->y, (e)->param)
#define MIRRORED(e) ((char)(e)->angle < 0)
/* one row at a time: walk both bit masks, A and B each UP or DOWN */
#define NEXT_UP(p) *p++
#define NEXT_DOWN(p) *p--
#define BIT_UP(m, v, p) m <<= 1; if (!m) { m = 1; v = *p++; }
#define BIT_DOWN(m, v, p) m >>= 1; if (!m) { m = 0x80000000; v = *p--; }
#define COLLIDE_ROWS(A, B)                                                    \
    for (y = top; y < bottom; y++) {                                          \
        pa = (unsigned int *)fa->pad_14 + (ia >> 5);                          \
        pb = (unsigned int *)fb->pad_14 + (ib >> 5);                          \
        ma = 1 << (ia & 31);                                                  \
        mb = 1 << (ib & 31);                                                  \
        va = NEXT_##A(pa);                                                    \
        vb = NEXT_##B(pb);                                                    \
        x = right;                                                            \
        do {                                                                  \
            hit = vb & mb;                                                    \
            if ((va & ma) && hit) {                                           \
                if (++hits > 7)                                               \
                    goto done;                                                \
            }                                                                 \
            BIT_##A(ma, va, pa)                                               \
            BIT_##B(mb, vb, pb)                                               \
            x--;                                                              \
        } while (x > 0);                                                      \
        ia += aw;                                                             \
        ib += bw;                                                             \
    }
#define WINSTATE (*(TitleState *)window_state)
#define VIDEO_SET(m) (((void (*)(VideoMode *))mode_change_cb)(m))

/* the game's random numbers: a lagged XOR over a 256-byte ring, inlined
 * wherever it is used (0x401e10, 0x4161b0) */
static __inline int rnd(void)
{
    int r;
    int j;
    int k;

    k = (unsigned char)(rnd_index - 0x2c);
    j = (unsigned char)(rnd_index + 4);
    r = *(int *)&rnd_table[k];
    rnd_index = j;
    *(int *)&rnd_table[j] ^= r;
    return r;
}

/* n again; SPECULATIVE: what the test was for is unknown. object_pre_update needs a test on n that leaves no code */
static __inline int num_in(int n)
{
    if (n == 0)
        return 0;
    return n;
}

/* frame f of animation a; LIKELY a helper of the original: three functions need its test, which leaves no code
 * (obj_battery_holder, obj_boss, particles_draw) */
static __inline int anim_frame_in(int a, int f)
{
    int r = anims[a].frames[f];

    if (r == 0)
        return 0;
    return r;
}

static __inline void reg_open_inline(const char *subkey)
{
    extern char reg_default[];       /* 0x453c14 */
    extern char reg_cur[];           /* 0x453c18 */
    extern HKEY reg_root;            /* 0x44b878 */
    extern char reg_path[];          /* 0x453298 */
    extern char unused_decl[];       /* not used (0x4522bc is the string ""), but the code of colour_nearest depends on the number of declarations */
    extern const char *app_company;  /* 0x449ad4 */
    extern const char *app_name;     /* 0x449ad8 */
    extern const char *app_ver;      /* 0x449adc */
    DWORD disp;

    if (!subkey)
        subkey = reg_default;
    if (reg_key && strcmp(subkey, reg_cur) == 0)
        return;
    reg_root = HKEY_CURRENT_USER;
    strcpy(reg_cur, subkey);
    if (reg_key)
        RegCloseKey(reg_key);
    if (_strnicmp(subkey, "HKEY_LOCAL_MACHINE:", 19) == 0) {
        reg_root = HKEY_LOCAL_MACHINE;
        subkey += 19;
    }
    if (subkey[0] == '\\')
        strcpy(reg_path, subkey + 1);
    else
        sprintf(reg_path, "Software\\%s\\%s\\%s\\%s",
                app_company, app_name, app_ver, subkey);
    RegCreateKeyExA(reg_root, reg_path, 0, "",
                    0, KEY_ALL_ACCESS, 0, &reg_key, &disp);
}

static __inline void enum_video_modes_inline(int (__cdecl *filter)(VideoMode38 *))
{
    int (__cdecl *fn)(VideoMode38 *) = (int (__cdecl *)(VideoMode38 *))one_4264e0;
    int i;
    VideoMode38 mode;

    if (filter)
        fn = filter;
    if (video_modes)
        mem_release(video_modes);
    video_modes = 0;
    mode_cnt = 0;
    mode_cap = 0;
    if (dd_ok || dd_alt) {
        if (!dd_modes) {
            mode_count = 0;
            ((void (__stdcall **)(void *, int, void *, void *, void *))(*(void ***)ddraw_object))[8](
                ddraw_object, 0, 0, 0, dd_mode_callback);
        }
        for (i = 0; i < mode_count; i++) {
            if (fn(&dd_modes[i])) {
                VideoMode38 *src = &dd_modes[i];
                mode_cnt++;
                if (mode_cnt > mode_cap) {
                    mode_cap = mode_cap > 0 ? mode_cap * 2 : 16;
                    video_modes = (VideoMode38 *)mem_resize(video_modes, mode_cap * sizeof(VideoMode38));
                }
                video_modes[mode_cnt - 1] = *src;
            }
        }
    }
    if (gdi_ok && !fullscreen_only) {
        memset(&mode, 0, sizeof(mode));
        mode.flag_1d = 0;
        mode.flag_1e = 0;
        mode.flag_1f = 0;
        mode.kind = 4;
        for (mode.bpp = 8; mode.bpp <= 32; mode.bpp += mode.bpp) {
            for (i = 0; gdi_res[i]; i++) {
                mode.width = (unsigned short)gdi_res[i];
                mode.height = gdi_res[i] >> 16;
                if (fn(&mode)) {
                    mode_cnt++;
                    if (mode_cnt > mode_cap) {
                        mode_cap = mode_cap > 0 ? mode_cap * 2 : 16;
                        video_modes = (VideoMode38 *)mem_resize(video_modes, mode_cap * sizeof(VideoMode38));
                    }
                    video_modes[mode_cnt - 1] = mode;
                }
            }
        }
    }
    qsort(video_modes, mode_cnt, sizeof(VideoMode38), video_mode_compare);
}

static __inline const char *galaxy_err_str_4255b0(int err)
{
    if (err == 0)
        return 0;
    switch (err) {
    case 2:  return "Music is Playing";
    case 3:  return "No Music Loaded";
    case 5:  return "Output Active";
    case 7:  return "Out of Channels";
    case 8:  return "Out of Instruments";
    case 9:  return "Out of Memory";
    case 10: return "Out of Pattern memory";
    case 11: return "Out of Sample memory";
    case 12: return "Device Busy";
    case 13: return "Could not write to device";
    case 14: return "Unsupported Device";
    case 15: return "Unsupported Format";
    case 16: return "Bad Parameter";
    default: return "Unknown error";
    }
}

static __inline unsigned char ddraw_check_in(int hr)
{
    unsigned int i;

    if (hr == 0)
        return 1;
    if (ddraw_err_silent)
        return 0;
    for (i = 0; i < 96; i++)
        if (ddraw_errors[i].code == hr)
            break;
    if (i == 96) {
        sprintf(ddraw_err_buf, "Unknown DirectDraw error code %08X", hr);
        ddraw_err_str = ddraw_err_buf;
        return 0;
    }
    ddraw_err_str = ddraw_errors[i].msg;
    return 0;
}

/* drop slot from p when less than 32 bytes remain in it (inlined in 0x42aa40) */
static __inline void pool_drop_small(Pool454970 *p, int slot)
{
    if (p->free_size[slot] < 0x20) {
        int i;
        for (i = slot; i < p->count - 1; i++) {
            p->free_size[i] = p->free_size[i + 1];
            p->total_size[i] = p->total_size[i + 1];
            p->ptr[i] = p->ptr[i + 1];
        }
        p->count--;
    }
}

static __inline void flip_note_in(void)
{
    flip_times[flip_pos] = time_ms();
    if (++flip_pos == 256)
        flip_pos = 0;
}

static __inline unsigned char flip_in(void)
{
    flip_note_in();
    return ddraw_check_in(((int (__stdcall **)(void *, void *, int))(*(void ***)primary_surfaces->ddsurf))[11](primary_surfaces->ddsurf, 0, 1));
}

static __inline SurfaceWrap *surface_get_in(int i)
{
    if (i == 0 && video_system == 4)
        return primary_surfaces;
    if (i >= primary_surface_count)
        return 0;
    return (&primary_surfaces)[i];
}

static __inline unsigned int timer_now_in(void)
{
    unsigned int now;

    if (timer_qpc_ok) {
        LARGE_INTEGER cnt;
        QueryPerformanceCounter(&cnt);
        __asm {
            mov edx, cnt.HighPart
            mov eax, cnt.LowPart
            div timer_freq
            mov cnt.LowPart, eax
        }
        now = cnt.LowPart;
    } else {
        now = timeGetTime();
    }
    return now - timer_base_ms;
}

/* the palette colour nearest to (r, g, b): from the RGB555 table, or searched for when that has none yet */
static __inline int pal_near(int r, int g, int b)
{
    int c = rgb555_lut[((((r & 0xf8) << 5) | (g & 0xf8)) << 2) | ((b >> 3) & 0x1f)];

    if (c != 1)
        return c;
    return colour_nearest(r, g, b);
}

static __inline void surf_link_in(SurfaceWrap *s)
{
    if (surface_list) {
        surface_list->prev = (ListNode *)s;
        s->next = (SurfaceWrap *)surface_list;
    }
    surface_list = (ListNode *)s;
}

static __inline unsigned char unlock_in(SurfaceWrap *s)
{
    if (!s) {
        if (!screen_pixels)
            return 0;
        surface_unlock(offscreen_surfaces[0]);
        screen_pixels = 0;
        screen_pitch = 0;
        return 1;
    }
    if (!s->pixels)
        return 0;
    if (s->kind == 5)
        ddraw_check(((int (__stdcall **)(void *, void *))(*(void ***)s->ddsurf))[32](s->ddsurf, s->pixels));
    s->pixels = 0;
    s->pitch = 0;
    return 1;
}

static __inline void surf_free_in(SurfaceWrap *s)
{
    if (!s || !s->kind)
        return;
    if (s->pixels) {
        if (s->kind == 5)
            dd_surface_unlock(s);
        s->pixels = 0;
        s->pitch = 0;
    }
    switch (s->kind) {
    case 4:
        break;
    case 5:
        dd_surface_release(s);
        break;
    }
    if (s->extra_buf)
        mem_release(s->extra_buf);
    surface_list_remove((ListNode *)s);
    memset(s, 0, sizeof(SurfaceWrap));
    mem_release(s);
}

/* SPECULATIVE: setting kind a second time; without it the compiler does not keep the pointer, as the game does */
static __inline void surf_free2_in(SurfaceWrap *s)
{
    int *kind;

    if (!s)
        return;
    kind = &s->kind;
    if (!s->kind)
        return;
    if (s->pixels) {
        surface_unlock(s);
        kind = &s->kind;
    }
    switch (*kind) {
    case 4:
        break;
    case 5:
        ddraw_check(((int (__stdcall **)(void *))(*(void ***)s->ddsurf))[2](s->ddsurf));
        break;
    }
    if (s->extra_buf)
        mem_release(s->extra_buf);
    surface_list_remove((ListNode *)s);
    memset(s, 0, sizeof(SurfaceWrap));
    mem_release(s);
}

static __inline unsigned char dd_open_in(VideoMode38 *m, unsigned char same)
{
    int i, level;
    SurfaceWrap **s;

    if (!same) {
        level = 0x11;
        if (!flag_4548d8)
            level = 0x13;
        if (!ddraw_check_in(((int (__stdcall **)(void *, HWND, int))(*(void ***)ddraw_object))[20](ddraw_object, main_window, level)))
            return 0;
    }
    if (!ddraw_check(((int (__stdcall **)(void *, int, int, int, int, int))(*(void ***)ddraw_object))[21](ddraw_object, m->width, m->height, m->bpp, 0, 0)))
        return 0;
    for (i = 0, s = &primary_surfaces; (int)s < (int)(&primary_surfaces + 3); s++, i++) {
        if (i < m->flag_1e) {
            (*s) = mem_alloc_zero(sizeof(SurfaceWrap));
            fast_memcpy((*s), m, 0x1c);
            (*s)->kind = 5;
            (*s)->mem_type = 1;
            (*s)->pixels = 0;
            (*s)->pitch = 0;
            (*s)->kind = 5;
        } else {
            (*s) = 0;
        }
    }
    dd_surface_create(primary_surfaces, m->flag_1e);
    surface_list_push((ListNode *)primary_surfaces);
    dd_backbuffers_attach(m);
    dd_palette_set();
    if (m->bpp > 8) {
        memset(desktop_pixfmt, 0, 32);
        desktop_pixfmt[0] = 32;
        ((int (__stdcall **)(void *, void *))(*(void ***)primary_surfaces->ddsurf))[21](primary_surfaces->ddsurf, desktop_pixfmt);
        video_mode_cur.has_masks = 1;
        video_mode_cur.r_mask = desktop_pixfmt[4];
        video_mode_cur.g_mask = desktop_pixfmt[5];
        video_mode_cur.b_mask = desktop_pixfmt[6];
    }
    dd_blitters_init();
    blit_hook = 0;
    return 1;
}

/* p again; SPECULATIVE like num_in: a test that leaves no code, for quad_draw_translucent */
static __inline unsigned char *ptr_in(unsigned char *p)
{
    if (p == 0)
        return 0;
    return p;
}

static __inline void reg_set_in(const char *subkey, const char *name, int val)
{
    reg_subkey_open(subkey);
    RegSetValueExA(reg_key, name, 0, REG_BINARY, (const BYTE *)&val, 4);
}

static __inline void reg_set_data_in(const char *subkey, const char *name, const void *data, int size)
{
    reg_subkey_open(subkey);
    RegSetValueExA(reg_key, name, 0, REG_BINARY, (const BYTE *)data, size);
}

static __inline void reg_set_data2_in(const char *subkey, const char *name, const void *data, int size)
{
    reg_open_inline(subkey);
    RegSetValueExA(reg_key, name, 0, REG_BINARY, (const BYTE *)data, size);
}

static __inline void blt_in(SurfaceWrap *dst, RECT *dr, SurfaceWrap *src, RECT *sr, int mode, int flag)
{
    BltArgs b;

    b.dst = dst;
    b.dst_rect = dr;
    b.src = src;
    b.src_rect = sr;
    b.field_10 = mode;
    b.field_14 = flag;
    if (video_system == 5)
        ((unsigned char (__fastcall *)(BltArgs *))(&val_4db240)[mode])(&b);
    else
        display_blit(&b);
}

/* is a direction or button pressed? */
static __inline int any_key(InputBits *in)
{
    return in->xdir || in->ydir || in->fire || in->jump;
}

/* the object at a byte offset in the list */
static __inline Object *object_at(int off)
{
    return (Object *)((char *)objects + off);
}

static __inline int dialog_in(int id, DLGPROC proc, LPARAM arg)
{
    unsigned int t = timer_now_in();
    unsigned char full = video_system == 5;
    int r;

    if (full)
        display_suspend(0);
    r = DialogBoxParamA(app_instance, MAKEINTRESOURCE(id), main_window, proc, arg);
    if (full)
        display_resume();
    timer_pause += timer_now_in() - t;
    return r;
}

static __inline LRESULT key_in(WPARAM wParam, LPARAM lParam)
{
    unsigned char down;
    unsigned int key;

    down = lParam >= 0;
    key = (lParam >> 16) & 0x100;
    if (flag_453bd4)
        down = 0;
    if (down == 1) {
        unsigned int t = timer_now_in();

        ss_next = t + ss_timeout;
        pwr_next = t + pwr_timeout;
        if (wParam == VK_F4 && (GetAsyncKeyState(VK_MENU) & 0x8000))
            quit_flag = 2;
    }
    if (wParam < 0x100 && !in_menu) {
        if (wParam == VK_PAUSE) {
            if (!pause_key)
                keys_held[key | wParam] ^= 1;
            pause_key ^= 1;
            return 0;
        }
        if (wParam == VK_RETURN && down == 1 && !flag_4548b8 && (keys_held[VK_MENU] || keys_held[0x100 | VK_MENU])) {
            display_lost ^= 1;
            return 0;
        }
        key |= wParam;
        if (key == VK_CAPITAL)
            keys_held[0x200] = GetKeyState(key) & 1;
        else if (key == VK_SCROLL)
            keys_held[0x202] = GetKeyState(key) & 1;
        else if (key == (0x100 | VK_NUMLOCK))
            keys_held[0x201] = GetKeyState(VK_NUMLOCK) & 1;
        key2_queue[key2_queue_count++ & 0xff] = key | (down ? 0 : 0x8000);
        keys_held[key] = down;
    }
    return 0;
}

static __inline int reg_get_in(const char *subkey, const char *name, int def)
{
    DWORD type, val, cb = 4;

    if (reg_enabled) {
        reg_subkey_open(subkey);
        if (RegQueryValueExA(reg_key, name, 0, &type, (BYTE *)&val, &cb) == 0 && cb == 4 && type == REG_BINARY)
            return val;
    }
    return def;
}

static __inline void reg_get_data_in(const char *subkey, const char *name, void *data, DWORD *size)
{
    DWORD type;

    if (reg_enabled) {
        reg_subkey_open(subkey);
        RegQueryValueExA(reg_key, name, 0, &type, (BYTE *)data, size);
    }
}

static __inline char *num_kb_in(int bytes)
{
    char *p = num_buf;
    int k = bytes;
    unsigned int n, div = 1;

    if (k < 0) {
        *p++ = '-';
        k = -k;
    }
    n = (k + 512) >> 10;
    while (n / (div * 1000))
        div *= 1000;
    while (div) {
        if (p <= num_buf + 1)
            sprintf(p, "%u", n / div);
        else
            sprintf(p, "%03u", n / div);
        p += strlen(p);
        n %= div;
        div /= 1000;
        if (div)
            *p++ = '.';
    }
    *p = 0;
    return num_buf;
}

static __inline int cpu_is_in(const char *vendor)
{
    return cpu_has_id && strncmp(cpu_vendor, vendor, 12) == 0;
}

static __inline unsigned int timer_ms_in(void)
{
    if (timer_qpc_ok) {
        LARGE_INTEGER c;

        QueryPerformanceCounter(&c);
        __asm {
            mov edx, c.HighPart
            mov eax, c.LowPart
            div timer_freq
            mov c.LowPart, eax
        }
        return c.LowPart;
    }
    return timeGetTime();
}

static __inline unsigned int timer_70_in(void)
{
    if (timer_qpc_ok) {
        LARGE_INTEGER c;

        QueryPerformanceCounter(&c);
        __asm {
            mov edx, c.HighPart
            mov eax, c.LowPart
            div timer_qpc_div
            mov c.LowPart, eax
        }
        return c.LowPart;
    }
    return timeGetTime() / 14;
}

static __inline void snd_icon_in(HWND hwnd)
{
    int on = (*(int *)&sfx_volume_scale & 0xff) * *(int *)&sfx_volume > 0;

    if (snd_icon_on != on) {
        snd_icon_on = on;
        SendDlgItemMessageA(hwnd, 0x405, STM_SETIMAGE, IMAGE_ICON, (LPARAM)snd_icons[on]);
    }
}

static __inline void mus_icon_in(HWND hwnd)
{
    int on = (*(int *)&music_volume_scale & 0xff) * *(int *)&music_volume > 0;

    if (mus_icon_on != on) {
        mus_icon_on = on;
        SendDlgItemMessageA(hwnd, 0x419, STM_SETIMAGE, IMAGE_ICON, (LPARAM)mus_icons[on]);
    }
}

static __inline int light_curve_in(int r)
{
    int v;

    __asm {
        mov eax, r
        mov ebx, 0x1340
        imul eax, eax
        mul ebx
        mov ebx, edx
        sar ebx, 31
        xor ebx, -1
        and edx, ebx
        mov v, edx
    }
    return v;
}
