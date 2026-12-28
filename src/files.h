/* files.h: Files. The variables with their address, then the functions.
 * A File record stands around a Win32 handle. */

extern char library_ready;                /* 0x4522ac */
extern int library_entry_count;                /* 0x4522a4 */
extern Entry34 *library_entries;         /* 0x4522b0 */
extern int uncompress(void *dst, unsigned long *dst_len,
                      void *src, unsigned long src_len); /* 0x42b970 */
extern int compress(void *dst, unsigned long *dst_len,
                    const void *src, unsigned long src_len); /* 0x42b8d0 */
extern File *library_file;               /* 0x4522a8 */
extern int file_read_packed(File *, void *, int, int); /* 0x410200 */
extern int file_magic;           /* 0x44dd04: 'FHND' */
extern char file_err_buf[512];   /* 0x456508 */
extern unsigned int crc32(unsigned int, const void *, unsigned int); /* 0x42b520 */
extern char *plib_name;          /* 0x44aadc */
extern PlibHdr plib_hdr;         /* 0x452288 */
unsigned char file_read(File *f, void *buf, unsigned int n);      /* 0x42ad10 */
unsigned char file_write(File *f, const void *buf, unsigned int n); /* 0x42ac40 */
int library_entry_load(int a, int b);                            /* 0x40fa00 */
void file_set_flag5(File *f);
char file_take_flag6(File *f);
BOOL file_flush(File *f);
char file_close(File *f);
DWORD file_tell(File *f);
DWORD file_seek(File *f, LONG pos);
DWORD file_seek_end(File *f, LONG pos);
DWORD file_skip(File *f, LONG n);
int library_load(int a, int b);
DWORD file_size(File *f);
int __stdcall memory_file_read(File *f, void *buf, int len, int *out);
void library_open(void);                   /* 0x40faf0 */
int library_find(const char *name);
int packed_read(File *f, void *dst, unsigned long dst_len);
int packed_write(File *f, const void *src, unsigned long src_len);
int library_entry_load(int name, int pool);
File *file_open_read(const char *path);
File *file_open_write(const char *path);
unsigned char file_write(File *f, const void *buf, unsigned int n);
unsigned char file_read(File *f, void *buf, unsigned int n);
unsigned int file_crc32(File *f, unsigned int len);
void library_open(void);
int file_read_packed(File *f, void *dst, int dst_len, int comp_len);
unsigned char file_exists(const char *name);
