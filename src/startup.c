/* startup.c: Start-up, settings and leaving.
 * Battery Check (1998), rebuilt to compile to Battery.exe's bytes. Each function has its address above it. */

/* The order of the includes and of the functions is ours: the compiler's code depends on it (docs/MATCHING.md). */
#include "structs.h"
#include "startup.h"
#include "dialogs.h"
#include "window.h"
#include "level.h"
#include "menu.h"
#include "player.h"
#include "objects.h"
#include "masks.h"
#include "events.h"
#include "particles.h"
#include "layers.h"
#include "anims.h"
#include "screen.h"
#include "display.h"
#include "input.h"
#include "sound.h"
#include "files.h"
#include "heap.h"
#include "netnode.h"
#include "stubs.h"
#include "behaviours.h"
#include "helpers.h"

extern int win_border_w;                /* 0x452c60 */

/* 0x41c1c0 */
void set_value(int v)
{
    value_453b8c = v;
}

/* 0x4249d0 */
void reg_flush(void)
{
    if (reg_key)
        RegFlushKey(reg_key);
}

/* 0x409440: finds and removes substring from command_line, returns nonzero if found */
unsigned char option_take(const char *sub)
{
    char *p = strstr(command_line, sub);
    unsigned int len = strlen(sub);

    if (p) {
        if (strlen(p) > len + 1)
            strcpy(p, p + len);
        else
            *p = '\0';
    }
    return p != 0;
}

/* 0x4239a0: is word a whole option in s; with cut, remove it from s and from the same place in the saved command line */
unsigned char option_find(char *s, char *word, char cut)
{
    char *p;
    int len;

    len = strlen(word);
    p = strstr(s, word);

    while (p) {
        char c = p[(unsigned int)len];
        if (c == ' ' || c == '\t' || c == 0) {
            if (cut) {
                int off = p - s;
                char *q;
                if (c == ' ' || c == '\t')
                    len++;
                memmove(p, p + len, strlen(p));
                q = command_line + off;
                memmove(q, command_line + off + len, strlen(q));
            }
            return 1;
        }
        p = strstr(p + 1, word);
    }
}

/* 0x424b80: write 4-byte REG_BINARY value to registry subkey */
void reg_write_int(const char *subkey, const char *name, int val)
{
    reg_open_inline(subkey);
    RegSetValueExA(reg_key, name, 0, REG_BINARY, (const BYTE *)&val, 4);
}

/* 0x4249f0: read 4-byte REG_BINARY value from registry subkey, or return defval */
int reg_read_int(const char *subkey, const char *name, int defval)
{
    DWORD cb = 4;
    int val;
    DWORD type;

    if (!reg_enabled)
        return defval;
    reg_open_inline(subkey);
    if (RegQueryValueExA(reg_key, name, 0, &type, (BYTE *)&val, &cb) == 0 && cb == 4 && type == REG_BINARY)
        return val;
    return defval;
}

/* 0x4248a0: open/create registry subkey (cached by path) */
void reg_subkey_open(const char *subkey)
{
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

/* 0x4085c0: load BATTERY.CFG and registry graphics preferences */
void config_load(void)
{
    File *f;
    unsigned int ver;

    config_defaults();
    f = file_open_read("BATTERY.CFG");
    if (f) {
        unsigned int expected = *(unsigned int *)(version_text + 2);
        file_set_flag5(f);
        file_read(f, &ver, 4);
        if (ver == expected) {
            file_read(f, config_block, 12);
            file_read(f, key_binds, 0x180);
            file_read(f, &sfx_volume, 4);
            file_read(f, &music_volume, 4);
            file_read(f, &sound_driver_pref, 4);
            file_read(f, &mix_flags, 4);
            file_read(f, &mix_rate, 4);
        }
        if (file_take_flag6(f))
            config_defaults();
        file_close(f);
    }
    mmx_on = (char)reg_read_int(0, "MMX Support", 1);
    hw_accel = (char)reg_read_int(0, "Hardware Acceleration", 1);
    textured_background = (char)reg_read_int(0, "Textured Background", 1);
    ambient_lighting = (char)reg_read_int(0, "Ambient Lighting", 1);
}

/* 0x408700: save BATTERY.CFG and registry graphics preferences */
void config_save(void)
{
    File *f;
    unsigned int ver;

    f = ((File *(*)(const char *, int))file_open_write)("BATTERY.CFG", 1);
    if (f) {
        file_set_flag5(f);
        ver = *(unsigned int *)(version_text + 2);
        file_write(f, &ver, 4);
        file_write(f, config_block, 12);
        file_write(f, key_binds, 0x180);
        file_write(f, &sfx_volume, 4);
        file_write(f, &music_volume, 4);
        file_write(f, &sound_driver_pref, 4);
        file_write(f, &mix_flags, 4);
        file_write(f, &mix_rate, 4);
        if (file_take_flag6(f))
            log_printf("Warning: Could not save config!");
        file_close(f);
    } else {
        log_printf("Warning: Could not save config!");
    }
    reg_write_int(0, "MMX Support", (unsigned char)mmx_on);
    reg_write_int(0, "Hardware Acceleration", (unsigned char)hw_accel);
    reg_write_int(0, "Textured Background", (unsigned char)textured_background);
    reg_write_int(0, "Ambient Lighting", (unsigned char)ambient_lighting);
}

/* 0x4233d0: find out which processor the machine has, log it and pick the block copy for a Pentium */
void cpu_detect(void)
{
    char name[64] = "";
    unsigned char vendor = 0;
    char dx[2][3] = { "SX", "DX" };
    char no[2][4] = { "No ", "" };

    if (!cpu_detect_44b864)
        return;
    cpu_id();
    fpu_id();
    if (cpu_features & 1)
        has_fpu = 1;
    if (cpu_features & 0x800000)
        flag_453b58 = 1;
    if (cpu_is_in("GenuineIntel")) {
        vendor = 0;
        strcpy(name, "Intel ");
    }
    if (cpu_is_in("AuthenticAMD")) {
        vendor = 1;
        strcpy(name, "AMD ");
    }
    if (cpu_is_in("AMD ISBETTER")) {
        vendor = 1;
        strcpy(name, "AMD ");
    }
    if (cpu_is_in("CyrixInstead")) {
        vendor = 3;
        strcpy(name, "Cyrix ");
    }
    if (cpu_is_in("UMC UMC UMC ")) {
        vendor = 4;
        strcpy(name, "United Microelectronics Corporation ");
    }
    if (cpu_is_in("NexGenDriven")) {
        vendor = 5;
        strcpy(name, "NexGen ");
    }
    if (cpu_family == 3) {
        strcat(name, "386 processor ");
        if (cpu_fpu == 2)
            strcat(name, "with 287 coprocessor unit");
        else if (cpu_fpu == 3)
            strcat(name, "with 387 coprocessor unit");
    } else if (cpu_family == 4) {
        if (vendor == 3)
            strcat(name, "5x86 processor");
        else
            sprintf(name + strlen(name), "486%s processor ", dx[cpu_fpu != 0]);
    } else if (cpu_family == 5) {
        if (vendor == 1) {
            if (cpu_model < 6)
                sprintf(name + strlen(name), "K5 (Model %u) ", cpu_model);
            else if (cpu_model < 8)
                sprintf(name + strlen(name), "K6 (Model %u) ", cpu_model);
            else if (cpu_model < 9)
                sprintf(name + strlen(name), "K6 3D (Model %u) ", cpu_model);
            else
                sprintf(name + strlen(name), "K6+ 3D (Model %u) ", cpu_model);
        } else if (vendor == 3)
            strcat(name, "6x86 ");
        else if (vendor == 5)
            strcat(name, "Nx586 ");
        else
            strcat(name, "Pentium ");
        if (flag_453b58)
            strcat(name, "MMX ");
        strcat(name, "processor ");
        if (!cpu_fpu)
            strcat(name, "(without coprocessor)");
    } else if (cpu_family == 6) {
        if (vendor == 0 && flag_453b58)
            strcat(name, "Pentium II ");
        else if (vendor == 3 && flag_453b58)
            strcat(name, "M2-MMX ");
        else {
            strcat(name, "Pentium Pro ");
            if (flag_453b58)
                strcat(name, "MMX ");
        }
        strcat(name, "processor ");
        if (!cpu_fpu)
            strcat(name, "(without coprocessor)");
    } else if (cpu_family > 6)
        sprintf(name + strlen(name), "Unknown processor, type %u ", cpu_family);
    log_printf("CPU: %sfound", name);
    if (cpu_has_id) {
        log_printf("CPU: Processor Vendor ID '%s', Family %u, Model %u, Stepping %u", cpu_vendor, cpu_family,
                   cpu_model, cpu_step);
        log_printf("CPU: Processor Features %08X (%sFPU, %sMMX)", cpu_features, no[cpu_features & 1],
                   no[(cpu_features >> 23) & 1]);
    } else
        log_printf("CPU: CPUID Not supported, no more information available");
    if (cpu_family == 4 && cpu_fpu)
        has_fpu = 1;
    if (has_fpu && cpu_family >= 5)
        fast_memcpy = (void *)memcpy_fpu;
}

/* 0x408460: initialize default config, joystick presence, audio, and keybinds */
void config_defaults(void)
{
    int i;

    config_block[0] = 0;
    for (i = 0; i < 4; i++)
        joy_ok[i][0] = (unsigned char)joystick_present(i);
    sound_driver_pref = 0;
    *(int *)&sfx_volume = 0x80;
    *(int *)&music_volume = 0x40;
    mix_rate = 0x5622;
    mix_flags = 3;

    key_binds[2] = 0x128;
    key_binds[0] = 0x126;
    key_binds[4] = 0x125;
    key_binds[6] = 0x127;
    key_binds[8] = 0x20;
    key_binds[10] = 0x0d;
    key_binds[12] = 0x111;
    key_binds[13] = 0x11;
    key_binds[14] = 0x10;

    key_binds[18] = 'S';
    key_binds[16] = 'W';
    key_binds[20] = 'A';
    key_binds[22] = 'D';
    key_binds[24] = 'H';
    key_binds[26] = 'F';
    key_binds[28] = 'G';
    key_binds[30] = 'J';

    for (i = 2; i < 6; i++) {
        key_binds[i * 16 + 2] = 0x404;
        key_binds[i * 16 + 0] = 0x403;
        key_binds[i * 16 + 4] = 0x401;
        key_binds[i * 16 + 6] = 0x402;
        key_binds[i * 16 + 8] = 0x801;
        key_binds[i * 16 + 12] = 0x802;
        key_binds[i * 16 + 10] = 0x804;
        key_binds[i * 16 + 14] = 0x840;
    }
}

/* 0x401c80: top-level game entry (video init, menu/level loop, shutdown) */
int game_main(void)
{
    VideoMode mode;

    idle();
    video_init(-1);
    memset(&mode, 0, sizeof(mode));
    mode.width = 640;
    mode.height = 480;
    mode.bpp = 8;
    mode.driver = video_driver_wanted;
    mode.pad_1d[0] = 0;
    if (!video_try_mode(&mode)) {
        mode.width = 640;
        mode.height = 400;
        if (!video_try_mode(&mode))
            video_mode_error(&mode);
    }
    game_init();
    config_load();
    command_line_parse();
    mode_option_set = 0;
    do {
        if (!skip_menu)
            menu_main(1);
        if (game_exit_state != EXIT_QUIT) {
            if (!quit_flag)
                levels_run();
        }
    } while (game_exit_state != EXIT_QUIT && !quit_flag);
    reg_flush();
    log_printf("total memory %u, largest block %u", mem_free_largest(), mem_free_total());
    log_printf("Normally exiting program");
    config_save();
    screen_clear();
    program_exit();
    return 0;
}

/* 0x40e980: game start-up: clear 80 event templates, seed state, fill the templates, set 8 bpp */
void game_init(void)
{
    cur_level.field_38 = 0;
    memset(event_info, 0, 80 * sizeof(Object));
    idle();
    dword_4daba4 = 1;
    player_count = 1;
    idle();
    set_value((int)zero_40e970);
    event_info_setup();
    ((void (*)(void))nothing_401560)();
    sprite_drawers_install(8);
    idle();
    game_exit_state = EXIT_NONE;
}

/* 0x4091c0: read the command line: options, then the level to start with (binnen.j2l when there is none) */
void command_line_parse(void)
{
    int i;
    unsigned char ok;

    skip_menu = 0;
    if (command_line && strlen(command_line)) {
        strupr(command_line);
        record_option = 0;
        if (option_take("-RECORD"))
            record_option = 1;
        val_4b00f4 = 0;
        cur_level.field_40 = 2;
        game_mode = 0;
        dword_4daba4 = 1;
        if (option_take("-NOTRIPLE"))
            triple_ok = 0;
        if (option_take("-MAXCACHE128"))
            max_cache = 128;
        if (option_take("-MAXCACHE32"))
            max_cache = 32;
        if (option_take("-MAXCACHE8"))
            max_cache = 8;
        if (option_take("-MAXCACHE2"))
            max_cache = 2;
        strcpy(cur_level.name, command_line);
        strupr(cur_level.name);
        i = strlen(cur_level.name);
        while (i > 0 && cur_level.name[i - 1] == ' ') {
            cur_level.name[i - 1] = 0;
            i--;
        }
        if (!strstr(cur_level.name, ".J2L"))
            strcat(cur_level.name, ".J2L");
        if (file_exists(cur_level.name)) {
            skip_menu = 1;
            val_4b12e4 = 0;
            player_count = dword_4daba4;
        } else {
            skip_menu = 1;
            val_4b12e4 = 0;
        }
        if (val_4b00f4) {
            val_4d7da0 = 0;
            strcpy(macro_name, command_line);
            if (!strstr(strupr(macro_name), ".J2M"))
                strcat(macro_name, ".J2M");
        }
    } else {
        strcpy(cur_level.name, "binnen.j2l");
        val_4b12e4 = 0;
    }
}

/* 0x41fde0: leave the program: sound, settings in the registry, display, window, memory */
void program_exit(void)
{
    RECT rc;
    HKEY key;
    DWORD disp;
    char path[256];
    int mix;

    if (program_exiting)
        return;
    program_exiting = 1;
    if (GetCurrentThreadId() != main_thread_id)
        SuspendThread(main_thread);
    flag_453b74 = 1;
    log_printf("");
    log_printf("---- Exiting program");
    if (byte_44c618) {
        log_printf("SND: Closing sound system");
        galaxy_music_stop();
        galaxy_output_stop();
        galaxy_exit();
        galaxy_music_free();
    }
    net_shutdown();
    GetWindowRect(main_window, &rc);
    if (video_system == 4) {
        saved_rect_ok = 1;
        saved_zoomed = IsZoomed(main_window);
        if (!saved_zoomed && !IsIconic(main_window)) {
            saved_x = rc.left;
            saved_y = rc.top;
            saved_w = rc.right - rc.left;
            saved_h = rc.bottom - rc.top;
        }
    }
    spy_save_position();
    mix = (-sound_driver_pref << 31) + mix_flags;
    if (flag_453bbc) {
        log_printf("WIN: Writing registry");
        if (video_system == 4 || video_system == 5)
            reg_set_in("System", "Last VideoMode", (unsigned char)*(int *)&video_driver_wanted);
        reg_set_in("System", "Free Scale", free_scale);
        reg_set_in("System", "Music Active", (unsigned char)*(int *)&music_volume_scale);
        reg_set_in("System", "Music Volume", *(int *)&music_volume);
        reg_set_in("System", "Sound FX Active", (unsigned char)*(int *)&sfx_volume_scale);
        reg_set_in("System", "Sound FX Volume", *(int *)&sfx_volume);
        reg_set_in("System", "Sound Mixing Options", mix);
        reg_set_in("System", "Sound Mixing Rate", mix_rate);
        reg_set_in("System", "Spy", spy_on);
        reg_set_in("System", "Window Snap Presets", scale_count);
        reg_set_data_in("System", "Window Snap Data", window_scales, scale_count * 8);
        if (saved_rect_ok)
            reg_set_data2_in("System", "Window Position", &saved_x, 0x2c);
        sprintf(path, "Software\\%s\\%s\\%s", app_company, app_name, app_ver);
        RegCreateKeyExA(HKEY_LOCAL_MACHINE, path, 0, "", 0, KEY_ALL_ACCESS, 0, &key, &disp);
        RegCloseKey(key);
    }
    directdraw_shutdown();
    UnhookWindowsHookEx(kbd_hook);
    if (spy_window) {
        log_printf("SPY: Closing spy");
        if (spy_window)
            SendMessageA(spy_window, WM_CLOSE, 0, 0);
    }
    while (DeleteMenu(window_menu, 0, MF_BYPOSITION))
        ;
    log_printf("WIN: Closing window");
    if (main_window)
        DestroyWindow(main_window);
    if (window_menu)
        DestroyMenu(window_menu);
    if (desktop_dc)
        DeleteDC(desktop_dc);
    if (reg_key)
        RegCloseKey(reg_key);
    if (handle_453bac)
        CloseHandle(handle_453bac);
    spy_close();
    if (command_line) {
        LocalFree(command_line);
        command_line = 0;
    }
    if (log_file) {
        file_close(log_file);
        log_file = 0;
    }
    mem_shutdown();
    log_printf("WIN: All done! Have a nice day");
    if (main_thread)
        CloseHandle(main_thread);
    if (log_mutex)
        CloseHandle(log_mutex);
    ExitProcess(0);
}

/* 0x420610: read the settings from the registry; when some are damaged a dialog says so and the defaults are used */
void settings_load(void)
{
    char path[0x100];
    DWORD size = 0x2c;
    HKEY key;
    unsigned int mix;

    flag_453bbc = 1;
    sprintf(path, "Software\\%s\\%s\\%s", app_company, app_name, app_ver);
    if (RegOpenKeyExA(HKEY_CURRENT_USER, path, 0, KEY_ALL_ACCESS, &key)) {
        log_printf("WIN: First time startup, using defaults");
        if (spy_on == -1)
            spy_on = 0;
        if (sound_driver_pref == -1)
            sound_driver_pref = 1;
        return;
    }
    if (!video_driver_wanted)
        video_driver_wanted = (unsigned char)reg_get_in("System", "Last VideoMode", 0);
    free_scale = reg_get_in("System", "Free Scale", 0);
    music_volume_scale = (char)reg_get_in("System", "Music Active", 1);
    *(int *)&music_volume = reg_get_in("System", "Music Volume", 80);
    sfx_volume_scale = (char)reg_get_in("System", "Sound FX Active", 1);
    *(int *)&sfx_volume = reg_get_in("System", "Sound FX Volume", 128);
    mix_rate = reg_get_in("System", "Sound Mixing Rate", 22050);
    mix = reg_get_in("System", "Sound Mixing Options", 0x8001);
    if (spy_on == -1)
        spy_on = reg_get_in("System", "Spy", 0);
    reg_get_data_in("System", "Window Position", &saved_x, &size);
    if ((free_scale != 0) == (unsigned char)free_scale && (music_volume_scale != 0) == (unsigned char)*(int *)&music_volume_scale
        && mix_rate % 11025 == 0) {
        DWORD len;

        scale_count = reg_get_in("System", "Window Snap Presets", 0);
        len = scale_count * 8;
        if (scale_count)
            reg_get_data_in("System", "Window Snap Data", window_scales, &len);
        mix_flags = mix & 0xff;
        if (sound_driver_pref == -1)
            sound_driver_pref = mix >> 31;
    } else {
        unsigned int t = timer_now_in();

        dialog_show(0x92, dlg_about, 0);
        timer_pause += timer_now_in() - t;
        spy_on = 0;
        sfx_volume_scale = 1;
        music_volume_scale = 1;
        sound_driver_pref = 1;
    }
    RegCloseKey(key);
}

/* 0x41cfb0: start of the program: one copy only, the clock, the command line, the log, the Windows version, the window, then the game */
int WINAPI WinMain(HINSTANCE hinst, HINSTANCE prev, LPSTR cmd_line, int show)
{
    int at;
    char os_name[64];
    int i;
    DWORD style;

    app_instance = hinst;
    if (!many_copies_ok) {
        char lock[MAX_PATH];

        sprintf(lock, "Lock_%s", app_name);
        handle_453bac = CreateFileMappingA((HANDLE)-1, 0, PAGE_READONLY, 0, 32, lock);
        if (handle_453bac && GetLastError() == ERROR_ALREADY_EXISTS)
            ExitProcess(1);
    }
    splash_show();
    strcpy(log_name, log_default);
    main_thread_id = GetCurrentThreadId();
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &main_thread, 0, 0, DUPLICATE_SAME_ACCESS);
    mem_init();
    QueryPerformanceFrequency(&timer_hz);
    timer_qpc_ok = (timer_hz.LowPart >= 1000 && timer_hz.HighPart == 0) ? 1 : 0;
    if (timer_qpc_ok)
        timer_freq = timer_hz.LowPart / 1000;
    if (timer_qpc_ok)
        timer_qpc_div = timer_hz.LowPart / 70;
    timer_base_ms = timer_ms_in();
    timer_base = timer_70_in();

    {
    char cmd[512];

    command_line = (char *)mem_alloc_zero(strlen(cmd_line) + 2);
    strcpy(command_line, cmd_line);
    strcpy(cmd, cmd_line);
    _strlwr(cmd);
    if (strstr(cmd, "-log=")) {
        int n = 5;
        char c;
        char *p;

        at = strstr(cmd, "-log=") - cmd;
        do {
            c = command_line[at + n];
            log_name[n - 5] = c;
            n++;
        } while (c && c != ' ');
        log_name[n - 6] = 0;
        memmove(cmd + at, cmd + at + n, strlen(cmd) - at);
        memmove(command_line + at, command_line + at + n, strlen(command_line) - at);
    }
    if (option_find(cmd, "-safe", 1))
        flag_453bc8 = 1;
    if (option_find(cmd, "-windowed", 1))
        video_driver_wanted = 1;
    if (option_find(cmd, "-fullscreen", 1))
        video_driver_wanted = 2;
    if (option_find(cmd, "-log", 1))
        log_on = 1;
    if (option_find(cmd, "-nolog", 1))
        log_on = 0;
    if (option_find(cmd, "-safelog", 1))
        log_flush = 1;
    if (option_find(cmd, "-spy", 1))
        spy_on = 1;
    if (option_find(cmd, "-nospy", 1))
        spy_on = 0;
    if (option_find(cmd, "-nosound", 1))
        byte_44c618 = 0;
    if (option_find(cmd, "-nodsound", 1))
        sound_driver_pref = 0;
    if (option_find(cmd, "-nonetwork", 1))
        network_on = 0;
    if (option_find(cmd, "-noddrawwin", 1))
        dd_alt = 0;
    if (option_find(cmd, "-noddraw", 1))
        dd_ok = 0;
    if (option_find(cmd, "-noddrawmemcheck", 1))
        byte_44c90c = 0;
    if (option_find(cmd, "-noreg", 1))
        reg_enabled = 0;
    if (option_find(cmd, "-nojoy", 1))
        joystick_enabled = 0;
    if (option_find(cmd, "-noerrtrap", 1))
        err_trap = 0;
    if (option_find(cmd, "-nocpucheck", 1))
        cpu_detect_44b864 = 0;
    if (flag_453bc8) {
        log_printf("WIN: Safe mode startup");
        video_driver_wanted = 4;
        byte_44c618 = 0;
        spy_on = 0;
        sound_driver_pref = 0;
        network_on = 0;
        joystick_enabled = 0;
        dd_ok = 0;
        dd_alt = 0;
        cpu_detect_44b864 = 0;
        err_trap = 0;
    }
    }
    if (strstr(command_line, "/?")) {
        dialog_show_param(0x87, dlg_options_help);
        ExitProcess(0);
    }
    log_mutex = CreateMutexA(0, 0, 0);
    if (log_on)
        log_file = ((File *(*)(const char *, int))file_open_write)(log_name, 1);
    GetModuleFileNameA(0, exe_path, MAX_PATH);
    log_printf("LOG: GRADE (Build 98-98W), Executable: %s", exe_path);
    log_printf("LOG: %s version %s", default_title, version_text);
    log_printf("");
    InitCommonControls();
    if (err_trap)
        SetUnhandledExceptionFilter((LPTOP_LEVEL_EXCEPTION_FILTER)crash_filter);
    memset(&mouse_buttons, 0, 0x18c);
    {
        OSVERSIONINFO os;
        HDC dc;

        os.dwOSVersionInfoSize = sizeof(os);
        GetVersionExA(&os);
        if (os.dwPlatformId == VER_PLATFORM_WIN32s) {
            MessageBoxA(main_window, "This program cannot be run under Win32s.\nYou must this program under Windows 95 or Windows NT.", 0,
                        MB_ICONERROR | MB_SETFOREGROUND);
            exit(3);
        }
        dc = GetDC(0);
        desktop_bpp = GetDeviceCaps(dc, BITSPIXEL);
        ReleaseDC(0, dc);
        if (desktop_bpp < 8) {
            MessageBoxA(main_window, "This program requires a 256 color display mode.", 0, MB_ICONERROR | MB_SETFOREGROUND);
            exit(2);
        }
        switch (os.dwPlatformId) {
        case VER_PLATFORM_WIN32_WINDOWS:
            strcpy(os_name, "Microsoft Windows");
            break;
        case VER_PLATFORM_WIN32_NT:
            is_nt = 1;
            strcpy(os_name, "Microsoft Windows NT");
            break;
        default:
            strcpy(os_name, "an unknown operating system");
            break;
        }
        if (strlen(os.szCSDVersion)) {
            strcat(os_name, " ");
            strcat(os_name, os.szCSDVersion);
        }
        log_printf("WIN: Running %s version %u.%u, Build %u", os_name, os.dwMajorVersion, os.dwMinorVersion, LOWORD(os.dwBuildNumber));
    }
    for (i = 0; i < 260; i++)
        rnd_table[i] = rnd_seed_table[i & 0xff];
    rnd_index = 0;
    keyboard_hook_install();
    desktop_dc = CreateCompatibleDC(0);
    screensaver_deadlines();
    cpu_detect();
    window_border_measure();
    window_classes_register();
    saved_x = saved_y = CW_USEDEFAULT;
    saved_rect_ok = 0;
    saved_field_4db294 = saved_field_4db298 = 0x90000000;
    saved_w = win_border_w + 320;
    saved_h = win_border_h + 240;
    saved_field_4db29c = saved_field_4db2a0 = 0x90000000;
    saved_zoomed = saved_field_4db2a4 = 0;
    settings_load();
    style = WS_OVERLAPPEDWINDOW;
    if (saved_zoomed)
        style |= WS_MAXIMIZE;
    main_window = CreateWindowExA(0x300, "DDWndClass", default_title, style & ~WS_VISIBLE, saved_x, saved_y,
                                  saved_w, saved_h, 0, 0, app_instance, 0);
    if (main_window) {
        directdraw_detect();
        spy_start();
        memset(joy_prev, 0, 0x280);
        net_init();
        sound_init();
        log_printf("---- Starting execution: invoke MainProg()");
        log_printf("");
        game_main();
        program_exit();
    }
    return 0;
}
