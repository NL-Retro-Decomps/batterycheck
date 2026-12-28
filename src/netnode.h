/* netnode.h: Network. The variables with their address, then the functions. */

extern unsigned char net_pending; /* 0x45ae40 */
extern HANDLE net_mutex;         /* 0x45ae44 */
extern NetNode *net_list;        /* 0x44df14 */
void net_dispatch(void);
