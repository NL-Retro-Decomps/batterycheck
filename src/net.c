/* The game's network layer: WinSock 1.1, TCP and SPX/IPX, driven by window messages in a thread of its own */
#include <windows.h>
#include <winsock.h>
#include <stdio.h>
#include <string.h>

extern void log_printf(char *fmt, ...);         /* 0x420d00 */
extern void *mem_alloc_zero(unsigned int size); /* 0x41ce20 */
extern void mem_release(void *p);               /* 0x41cfa0 */
extern unsigned int time_ms(void);            /* 0x41fcd0 */

#define NET_MAGIC 0x4b434f53                    /* "SOCK" */
#define WM_NET_TCP (WM_USER + 1)
#define WM_NET_UDP (WM_USER + 2)

#pragma pack(2)
typedef struct NetNodeId {
    char net[4], node[6];
} NetNodeId;
typedef struct NetAddr {
    unsigned short ip;                          /* 0x00: 1 for TCP/IP, 0 for IPX */
    union {
        struct {
            unsigned short port;                /* 0x02 */
            unsigned int host;                  /* 0x04 */
        } in;
        struct {
            NetNodeId id;                       /* 0x02 */
            unsigned short port;                /* 0x0c */
        } ipx;
    } u;
} NetAddr;
#pragma pack()
typedef struct SockaddrIpx {
    unsigned short family;
    NetNodeId id;
    unsigned short port;
} SockaddrIpx;

typedef struct NetData {                        /* bytes that came in on a connection */
    struct NetData *next;                       /* 0x00 */
    unsigned int used;                          /* 0x04 */
    unsigned int pos;                           /* 0x08 */
    char data[0x2000];                          /* 0x0c */
} NetData;

typedef struct NetPacket {                      /* a datagram */
    struct NetPacket *next;                     /* 0x00 */
    NetAddr from;                               /* 0x04 */
    unsigned int time;                          /* 0x14 */
    int size;                                   /* 0x18 */
    char data[0x200];                           /* 0x1c */
} NetPacket;

typedef struct NetSock {
    unsigned int magic;                         /* 0x00 */
    struct NetSock *next;                       /* 0x04: the list is sorted by socket */
    SOCKET s;                                   /* 0x08 */
    unsigned char state;                        /* 0x0c: 2 datagrams, 3 and 4 a connection */
    unsigned char closed;                       /* 0x0d */
    void *buf;                                  /* 0x10 */
    void *first, *last;                         /* 0x14, 0x18 */
    void (*cb)(struct NetSock *);               /* 0x1c */
    NetAddr local, remote;                      /* 0x20, 0x2e */
    int max_packets;                            /* 0x3c */
    int packets, bytes;                         /* 0x40, 0x44 */
} NetSock;

typedef struct NetWsaErr {
    unsigned char fatal, code;
    int wsa;
    char *text;
} NetWsaErr;
typedef struct NetErr {
    unsigned char code;
    char *text;
} NetErr;

extern char network_on_44b86c;                  /* 0x44b86c */
extern HINSTANCE hinst_453b60;                  /* 0x453b60 */
extern NetSock net_head_44df10;                 /* 0x44df10 */
extern NetWsaErr net_wsa_errs_44df58[31];       /* 0x44df58 */
extern NetErr net_errs_44e0d0[3];               /* 0x44e0d0 */
extern unsigned int net_magic_44e438;           /* 0x44e438 */
extern const unsigned short net_families_446430[2]; /* 0x446430 */
extern const int net_protos_446440[2];          /* 0x446440 */
extern unsigned char net_pending_45ae40;        /* 0x45ae40 */
extern HANDLE net_mutex_45ae44;                 /* 0x45ae44 */
extern NetSock *net_socks_45ae48[2];            /* 0x45ae48 */
extern unsigned short net_msg_45ae50;           /* 0x45ae50 */
extern unsigned char net_up_45ae54;             /* 0x45ae54 */
extern char *net_err_text_45ae58;               /* 0x45ae58 */
extern int net_err_45ae5c;                      /* 0x45ae5c */
extern DWORD net_thread_id_456d28;              /* 0x456d28 */
extern char net_host_456d30[128];               /* 0x456d30 */
extern unsigned short net_msg_err_456db0;       /* 0x456db0 */
extern char net_err_buf_456db8[];               /* 0x456db8 */
extern HANDLE net_thread_456df8;                /* 0x456df8 */
extern HWND net_window_456dfc;                  /* 0x456dfc */

static __inline void net_wsa_error(NetSock *s)
{
    int e = WSAGetLastError();
    unsigned int i;
    for (i = 0; i < 31; i++)
        if (net_wsa_errs_44df58[i].wsa == e) {
            net_err_45ae5c = net_wsa_errs_44df58[i].code;
            net_err_text_45ae58 = net_wsa_errs_44df58[i].text;
            if (net_wsa_errs_44df58[i].fatal && s)
                s->closed = 1;
            break;
        }
    if (i == 31) {
        sprintf(net_err_buf_456db8, "Unknown Error %u", e);
        net_err_45ae5c = 1;
        net_err_text_45ae58 = net_err_buf_456db8;
    }
}

static __inline void net_error(int code)
{
    unsigned int i;
    net_err_45ae5c = code;
    for (i = 0; i < 3; i++)
        if (net_errs_44e0d0[i].code == code) {
            net_err_text_45ae58 = net_errs_44e0d0[i].text;
            break;
        }
}

static __inline void net_insert(NetSock *s)
{
    NetSock *p = &net_head_44df10;
    SOCKET k = s->s;
    while (p->next && p->next->s < k)
        p = p->next;
    s->next = p->next;
    p->next = s;
}

static __inline NetSock *net_find(SOCKET s)
{
    NetSock *p = net_head_44df10.next;
    while (p && p->next && p->s < s)
        p = p->next;
    if (p->s == s)
        return p;
    return 0;
}

static __inline unsigned char net_is_sock(NetSock *s)
{
    return s->magic == NET_MAGIC;
}

static __inline unsigned char net_full(NetData *d)
{
    return d->used >= sizeof d->data;
}

static __inline void net_addr(NetAddr *a, struct sockaddr *sa)
{
    if (sa->sa_family == AF_INET) {
        a->ip = 1;
        a->u.in.port = ntohs(((struct sockaddr_in *)sa)->sin_port);
        a->u.in.host = ntohl(((struct sockaddr_in *)sa)->sin_addr.s_addr);
    } else if (sa->sa_family == AF_IPX) {
        a->ip = 0;
        a->u.ipx.port = ntohs(((SockaddrIpx *)sa)->port);
        a->u.ipx.id = ((SockaddrIpx *)sa)->id;
    }
}

DWORD net_thread(HANDLE ready);

/* 0x42c5d0: start WinSock, the network thread and a datagram socket for IPX and one for UDP */
void net_init(void)
{
    WSADATA wsa;
    HANDLE ready;
    int i;
    if (!network_on_44b86c)
        return;
    if (WSAStartup(0x101, &wsa)) {
        log_printf("NET: WinSock not found or could not initialize, no network support");
        return;
    }
    if (wsa.wVersion != 0x101) {
        log_printf("NET: Unsupported WinSock version %u.%u, no network support", LOBYTE(wsa.wVersion), HIBYTE(wsa.wVersion));
        WSACleanup();
        return;
    }
    gethostname(net_host_456d30, 127);
    log_printf("NET: WinSock v%u.%u \"%s\", Status: %s, Host: %s", LOBYTE(wsa.wHighVersion), HIBYTE(wsa.wHighVersion),
               wsa.szDescription, wsa.szSystemStatus, net_host_456d30);
    net_mutex_45ae44 = CreateMutexA(0, 0, 0);
    ready = CreateEventA(0, 0, 0, 0);
    net_thread_456df8 = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)net_thread, ready, 0, &net_thread_id_456d28);
    SetThreadPriority(net_thread_456df8, THREAD_PRIORITY_TIME_CRITICAL);
    WaitForSingleObject(ready, INFINITE);
    CloseHandle(ready);
    for (i = 0; i < 2; i++) {
        struct sockaddr sa = {0, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
        int len = sizeof sa, on = 1;
        NetSock *s = mem_alloc_zero(sizeof(NetSock));
        s->s = socket(net_families_446430[i], SOCK_DGRAM, net_protos_446440[i]);
        if (s->s == INVALID_SOCKET) {
            net_wsa_error(s);
            mem_release(s);
        } else {
            net_socks_45ae48[i] = s;
            WSAAsyncSelect(s->s, net_window_456dfc, WM_NET_UDP, FD_READ | FD_WRITE);
            setsockopt(s->s, SOL_SOCKET, SO_BROADCAST, (char *)&on, sizeof on);
            s->magic = net_magic_44e438;
            s->state = 2;
            s->max_packets = 550;
            sa.sa_family = net_families_446430[i];
            bind(s->s, &sa, sizeof sa);
            getsockname(s->s, &sa, &len);
            net_addr(&s->local, &sa);
            net_insert(s);
        }
    }
    net_up_45ae54 = 1;
}

unsigned char net_close(NetSock *s);

/* 0x42c920: close every socket and stop WinSock */
void net_shutdown(void)
{
    NetSock *s, *next;
    int i;
    if (!net_up_45ae54)
        return;
    log_printf("NET: Closing network system");
    for (i = 0; i < 2; i++)
        if (net_socks_45ae48[i])
            net_close(net_socks_45ae48[i]);
    for (s = net_head_44df10.next; s; s = next) {
        next = s->next;
        net_close(s);
    }
    WSACleanup();
    CloseHandle(net_mutex_45ae44);
    CloseHandle(net_thread_456df8);
    net_up_45ae54 = 0;
}

/* 0x42c9a0: netClose: close a socket and free what it still holds; 0 when it is not one of ours */
unsigned char net_close(NetSock *s)
{
    NetSock *p;
    NetData *d;
    if (!s || s->state >= 5 || !net_is_sock(s)) {
        net_error(22);
        log_printf("NET: %s failed: %s", "netClose", net_err_text_45ae58);
        return 0;
    }
    WaitForSingleObject(net_mutex_45ae44, INFINITE);
    closesocket(s->s);
    p = &net_head_44df10;
    while (p->next && p->next != s)
        p = p->next;
    if (!p->next) {
        ReleaseMutex(net_mutex_45ae44);
        net_error(22);
        log_printf("NET: %s failed: %s", "netClose", net_err_text_45ae58);
        return 0;
    }
    p->next = s->next;
    d = s->first;
    while (d) {
        NetData *old = d;
        d = d->next;
        mem_release(old);
    }
    if (s->buf)
        mem_release(s->buf);
    memset(s, 0, sizeof *s);
    mem_release(s);
    ReleaseMutex(net_mutex_45ae44);
    return 1;
}

/* 0x42cb00: the network thread: a hidden window for the socket messages */
DWORD net_thread(HANDLE ready)
{
    MSG msg;
    net_window_456dfc = CreateWindowExA(0, "DDWinSock", "WinSock Window", 0, 0, 0, 0, 0, 0, 0, hinst_453b60, 0);
    SetEvent(ready);
    while (GetMessageA(&msg, net_window_456dfc, 0, 0))
        DispatchMessageA(&msg);
    return 0;
}

/* 0x42cb90: the window procedure of DDWinSock: data, connections and closed sockets */
LRESULT CALLBACK net_window_proc(HWND wnd, WORD msg, WPARAM wp, LPARAM lp)
{
    struct sockaddr sa;
    WORD err = HIWORD(lp);
    if (msg >= WM_USER + 1 && msg <= WM_USER + 5) {
        if (msg >= WM_USER + 3) {
            net_msg_err_456db0 = err;
            net_msg_45ae50 = msg;
            return 0;
        }
        WaitForSingleObject(net_mutex_45ae44, INFINITE);
        if (msg == WM_NET_TCP) {
            if (LOWORD(lp) == FD_READ) {
                NetSock *s = net_find(wp);
                if (s) {
                    int n;
                    NetData *d = s->last;
                    if (!d || net_full(d)) {
                        d = mem_alloc_zero(sizeof(NetData));
                        if (!s->first)
                            s->first = d;
                        else
                            ((NetData *)s->last)->next = d;
                        s->last = d;
                    }
                    n = recv(wp, d->data + d->used, sizeof d->data - d->used, 0);
                    if (n != SOCKET_ERROR) {
                        d->used += n;
                        s->bytes += n;
                    }
                }
            } else if (LOWORD(lp) == FD_CLOSE) {
                NetSock *s = net_find(wp);
                if (s)
                    s->closed = 1;
            } else if (LOWORD(lp) == FD_ACCEPT) {
                int len = sizeof sa;
                SOCKET c = accept(wp, &sa, &len);
                if (c != INVALID_SOCKET) {
                    NetSock *s = net_find(wp), *n;
                    if (s) {
                        WSAAsyncSelect(c, net_window_456dfc, WM_NET_TCP, FD_READ | FD_WRITE | FD_CLOSE);
                        n = mem_alloc_zero(sizeof(NetSock));
                        n->s = c;
                        n->state = 4;
                        n->max_packets = s->max_packets;
                        n->cb = s->cb;
                        n->magic = net_magic_44e438;
                        net_addr(&n->remote, &sa);
                        net_insert(n);
                        net_pending_45ae40 = 1;
                    }
                }
            } else if (LOWORD(lp) == FD_CONNECT) {
                net_msg_err_456db0 = err;
                net_msg_45ae50 = WM_USER + 64;
            }
        } else if (msg == WM_NET_UDP) {
            if (LOWORD(lp) == FD_READ) {
                int len = sizeof sa;
                NetSock *s = net_find(wp);
                if (s) {
                    NetPacket *p = mem_alloc_zero(sizeof(NetPacket));
                    p->size = recvfrom(wp, p->data, sizeof p->data, 0, &sa, &len);
                    if (p->size && p->size != SOCKET_ERROR) {
                        if (!s->first) {
                            s->first = p;
                            s->last = p;
                        } else {
                            ((NetPacket *)s->last)->next = p;
                            s->last = p;
                        }
                        s->packets++;
                        s->bytes += p->size;
                        if (s->packets > s->max_packets) {
                            NetPacket *old = s->first;
                            s->packets--;
                            s->bytes -= old->size;
                            s->first = old->next;
                            mem_release(old);
                        }
                        p->time = time_ms();
                        net_addr(&p->from, &sa);
                    } else
                        mem_release(p);
                }
            }
        }
        ReleaseMutex(net_mutex_45ae44);
        return 0;
    }
    return DefWindowProcA(wnd, msg, wp, lp);
}

/* 0x42d050, which tells the owner of a listening socket about new connections, is in battery.c */
