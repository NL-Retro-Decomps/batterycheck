/* files.c: Files.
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
#include "heap.h"
#include "files.h"
#include "netnode.h"
#include "stubs.h"
#include "behaviours.h"
#include "helpers.h"

/* 0x42ac10 */
void file_set_flag5(File *f)
{
    if (f)
        f->flag_05 = 1;
}

/* 0x42ac20: flag 6, then both flags cleared */
char file_take_flag6(File *f)
{
    char r;

    if (f == 0)
        return 0;
    r = f->flag_06;
    f->flag_06 = 0;
    f->flag_05 = 0;
    return r;
}

/* 0x42ade0 */
BOOL file_flush(File *f)
{
    return FlushFileBuffers(f->handle);
}

/* 0x42ae00: close and free the record; 0 when CloseHandle failed */
char file_close(File *f)
{
    char ok;

    ok = 1;
    if (f == 0)
        return 0;
    if (!CloseHandle(f->handle))
        ok = 0;
    memset(f, 0, sizeof(File));
    mem_release(f);
    return ok;
}

/* 0x42ae40 */
DWORD file_tell(File *f)
{
    if (f == 0)
        return 0;
    return SetFilePointer(f->handle, 0, 0, FILE_CURRENT);
}

/* 0x42ae60 */
DWORD file_seek(File *f, LONG pos)
{
    if (f == 0)
        return 0;
    return SetFilePointer(f->handle, pos, 0, FILE_BEGIN);
}

/* 0x42ae80 */
DWORD file_seek_end(File *f, LONG pos)
{
    if (f == 0)
        return 0;
    return SetFilePointer(f->handle, pos, 0, FILE_END);
}

/* 0x42aea0 */
DWORD file_skip(File *f, LONG n)
{
    if (f == 0)
        return 0;
    return SetFilePointer(f->handle, n, 0, FILE_CURRENT);
}

/* 0x40fa70 */
int library_load(int a, int b)
{
    return library_entry_load(a, b);
}

/* 0x42aec0: file size via SetFilePointer (save pos, seek end, restore pos) */
DWORD file_size(File *f)
{
    DWORD pos;
    DWORD end;

    if (f == 0)
        return 0;
    pos = SetFilePointer(f->handle, 0, 0, FILE_CURRENT);
    end = SetFilePointer(f->handle, 0, 0, FILE_END);
    SetFilePointer(f->handle, pos, 0, FILE_BEGIN);
    return end;
}

/* 0x424260: __stdcall clamped file read (reads min(len, remaining), writes *out) */
int __stdcall memory_file_read(File *f, void *buf, int len, int *out)
{
    int rem;

    rem = file_size(f);
    rem -= file_tell(f);
    if (len < rem)
        rem = len;
    file_read(f, buf, rem);
    *out = rem;
    return 0;
}

/* 0x40fa90: find entry by name (case-insensitive) in library_entries; -1 if not found */
int library_find(const char *name)
{
    int i;

    if (!library_ready)
        library_open();
    for (i = 0; i < library_entry_count; i++)
        if (stricmp(library_entries[i].name, name) == 0)
            break;
    if (i == library_entry_count)
        return -1;
    return i;
}

/* 0x41b1e0: reads 4-byte compressed size, allocates buffer, reads and uncompresses via zlib */
int packed_read(File *f, void *dst, unsigned long dst_len)
{
    unsigned long comp_size;
    void *buf;
    int ret;

    file_read(f, &comp_size, 4);
    buf = mem_alloc1(comp_size);
    file_read(f, buf, comp_size);
    ret = uncompress(dst, &dst_len, buf, comp_size);
    mem_free1(buf);
    return ret;
}

/* 0x41b170: compresses buffer via zlib and writes 4-byte length + compressed payload to File */
int packed_write(File *f, const void *src, unsigned long src_len)
{
    unsigned long comp_size = src_len + 0x2000;
    void *buf;
    int ret;

    buf = mem_alloc1(comp_size);
    ret = compress(buf, &comp_size, src, src_len);
    file_write(f, &comp_size, 4);
    file_write(f, buf, comp_size);
    mem_free1(buf);
    return ret;
}

/* 0x40fa00: load named entry from library_entries into pool */
int library_entry_load(int name, int pool)
{
    int idx = library_find((const char *)name);
    void *buf = pool_alloc((unsigned char)pool, library_entries[idx].uncomp_size);

    file_seek(library_file, library_entries[idx].offset);
    file_read_packed(library_file, buf, library_entries[idx].uncomp_size, library_entries[idx].comp_size);
    return (int)buf;
}

/* 0x42ab10: open file for reading */
File *file_open_read(const char *path)
{
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, 0,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, 0);
    File *f;

    if (h == INVALID_HANDLE_VALUE)
        return 0;
    f = (File *)mem_alloc_zero(sizeof(File));
    f->mode = 0;
    f->handle = h;
    strcpy(f->path, path);
    f->magic = file_magic;
    return f;
}

/* 0x42ab90: open file for writing */
File *file_open_write(const char *path)
{
    HANDLE h = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, 0,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, 0);
    File *f;

    if (h == INVALID_HANDLE_VALUE)
        return 0;
    f = (File *)mem_alloc_zero(sizeof(File));
    f->mode = 1;
    f->handle = h;
    strcpy(f->path, path);
    f->magic = file_magic;
    return f;
}

/* 0x42ac40: write bytes to File, reporting fatal error unless flag_05 is set */
unsigned char file_write(File *f, const void *buf, unsigned int n)
{
    DWORD written;

    if (!f || f->mode != 1 || f->flag_06)
        return 0;
    if (n == 0)
        return 1;
    if (WriteFile(f->handle, buf, n, &written, 0) && written == n)
        return 1;
    if (f->flag_05) {
        f->flag_06 = 1;
        return 0;
    }
    if (GetLastError() == 0 && written != n) {
        error_dialog("Fatal Error in %s on file \"%s\", error: %s",
                     "fileWrite", f->path, "Unable to write all bytes");
        return 0;
    }
    FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(), 0x400,
                   file_err_buf, 0x1fe, 0);
    error_dialog("Fatal Error in %s on file \"%s\", error: %s",
                 "fileWrite", f->path, file_err_buf);
    return 0;
}

/* 0x42ad10: read bytes from File, reporting fatal error unless flag_05 is set */
unsigned char file_read(File *f, void *buf, unsigned int n)
{
    DWORD got;

    if (!f || f->mode != 0 || f->flag_06)
        return 0;
    if (n == 0)
        return 1;
    if (ReadFile(f->handle, buf, n, &got, 0) && got == n)
        return 1;
    if (f->flag_05) {
        f->flag_06 = 1;
        return 0;
    }
    if (GetLastError() == 0 && got != n) {
        error_dialog("Fatal Error in %s on file \"%s\", error: %s",
                     "fileRead", f->path, "Input past end of file");
        return 0;
    }
    FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(), 0x400,
                   file_err_buf, 0x1fe, 0);
    error_dialog("Fatal Error in %s on file \"%s\", error: %s",
                 "fileRead", f->path, file_err_buf);
    return 0;
}

/* 0x410170: compute CRC32 over len bytes of File* in 32KB chunks, restoring pos */
unsigned int file_crc32(File *f, unsigned int len)
{
    unsigned int pos;
    unsigned int crc;
    void *buf;
    unsigned int chunk;

    pos = file_tell(f);
    crc = 0;
    buf = mem_alloc1(0x8000);
    while (len != 0) {
        chunk = (len > 0x8000) ? 0x8000 : len;
        file_read(f, buf, chunk);
        crc = crc32(crc, buf, chunk);
        len -= chunk;
    }
    mem_free1(buf);
    file_seek(f, pos);
    return crc;
}

/* 0x40faf0: open and validate PLIB archive and decompress entry directory */
void library_open(void)
{
    int base_off;
    int i;

    library_file = file_open_read(plib_name);
    if (!library_file)
        error_reinstall("Could not find the library file '%s'.", plib_name);
    file_read(library_file, &plib_hdr, sizeof(PlibHdr));
    if (memcmp(plib_hdr.magic, "PLIB\xde\xad\xba\xbe", 8) != 0 ||
        plib_hdr.version != 0x100 ||
        plib_hdr.file_len != (unsigned int)file_size(library_file) ||
        plib_hdr.crc != file_crc32(library_file, plib_hdr.file_len - 0x1c)) {
        error_reinstall("The library file '%s' is incomplete, corrupt or of an unknown version.", plib_name);
    }
    library_entries = (Entry34 *)mem_alloc1(plib_hdr.dir_uncomp);
    file_read_packed(library_file, library_entries, plib_hdr.dir_uncomp, plib_hdr.dir_comp);
    base_off = file_tell(library_file);
    library_entry_count = plib_hdr.dir_uncomp / sizeof(Entry34);
    for (i = 0; i < library_entry_count; i++)
        library_entries[i].offset += base_off;
    library_ready = 1;
}

/* 0x410200: read comp_len bytes from f and uncompress them to dst; 0, -9 read error, -6 bad data, -8 other */
int file_read_packed(File *f, void *dst, int dst_len, int comp_len)
{
    void *buf;
    int err;

    idle();
    buf = mem_alloc1(comp_len);
    file_set_flag5(f);
    file_read(f, buf, comp_len);
    if (file_take_flag6(f)) {
        mem_free1(buf);
        return -9;
    }
    err = uncompress(dst, (unsigned long *)&dst_len, buf, comp_len);
    mem_free1(buf);
    idle();
    if (err != -3)
        return err ? -8 : 0;
    return -6;
}

/* 0x42af10: is there a file (not a directory) of this name */
unsigned char file_exists(const char *name)
{
    unsigned int attr = GetFileAttributesA(name);
    unsigned char a;

    if (attr == 0xffffffff)
        return 0;
    a = ~attr;
    a = a >> 4;
    a &= 1;
    return a;
}
