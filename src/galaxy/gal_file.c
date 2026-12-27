/* GALAXY: the default functions for memory and files */
#include "galaxy.h"

/* 0x42e010: the default functions for memory and files */
void *gal_malloc(unsigned int n)
{
    return malloc(n);
}

/* 0x42e020: */
void *gal_realloc(void *p, unsigned int n)
{
    return realloc(p, n);
}

/* 0x42e040: */
void gal_free(void *p)
{
    free(p);
}

/* 0x42e050: */
int gal_fseek(void *f, int offset, int whence)
{
    return fseek(f, offset, whence);
}

/* 0x42e070: */
int gal_fread(void *p, int size, int n, void *f)
{
    return fread(p, size, n, f);
}

/* 0x42e090: */
int gal_fwrite(void *p, int size, int n, void *f)
{
    return fwrite(p, size, n, f);
}

/* 0x42e0b0: */
int gal_ftell(void *f)
{
    return ftell(f);
}

/* 0x42e0c0: a "file" in memory; it knows no end */
int gal_mem_seek(MemFile *f, int offset, int whence)
{
    switch (whence) {
    case SEEK_SET:
        f->pos = f->start + offset;
        return 0;
    case SEEK_CUR:
        f->pos += offset;
        return 0;
    case SEEK_END:
        return 1;
    }
    return 1;
}

/* 0x42e100: */
int gal_mem_read(void *p, int size, int n, MemFile *f)
{
    memcpy(p, f->pos, size * n);
    f->pos += size * n;
    return n;
}

/* 0x42e140: */
int gal_mem_write(void *p, int size, int n, MemFile *f)
{
    memcpy(f->pos, p, size * n);
    f->pos += size * n;
    return n;
}

/* 0x42e180: */
int gal_mem_tell(MemFile *f)
{
    return f->pos - f->start;
}
