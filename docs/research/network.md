# Network, spy window, splash screen, title bar

Status: OPEN (code only, not run; who opens a connection in the game is not known)

## Summary

The functions at 0x42BA30 to 0x42E00F, in `src/title.c`, `src/net.c`, `src/spy.c` and `src/splash.c`. The network layer is
WinSock 1.1 with TCP/IP and IPX. The spy window shows the game's log. Both have a thread of their own.

## Findings

Network:

- CONFIRMED (code 0x42c5d0): the start makes a mutex, a thread, and two datagram sockets, one for IPX and one for UDP (families 6
  and 2 at 0x446430), each with room for 550 packets. `-nonetwork` switches it off (0x44b86c).
- CONFIRMED (code 0x42cb00, 0x42cb90): the thread owns a hidden `DDWinSock` window. WinSock posts 0x401 to it for connections and
  0x402 for datagrams. A connection's data is kept in blocks of 0x2000 bytes, a datagram in a packet of at most 0x200 bytes. When a
  socket has more than its room, the oldest packet is dropped.
- CONFIRMED (code 0x42c9a0): a socket record is 0x48 bytes and starts with `SOCK`. The list at 0x44df10 is sorted by socket.
- CONFIRMED (code 0x42cb90, 0x42d050): an accepted connection gets state 4. The main thread sets it to 3 and calls the callback of the
  listening socket.

Spy window:

- CONFIRMED (code 0x42d310): dialog 0x66. A line that starts with `VID:`, `SPY:`, `NET:`, `WIN:`, `MEM:` or `SND:` gets a colour of
  its own. Control 0x413 shows the memory in use, renewed every 250 ms. Button 0x3e8 empties the list, 0x414 logs the memory pools
  (0x42a0c0).
- CONFIRMED (code 0x42d0e0): it opens when 0x44b868 is not 0; that is the registry value `Spy` (0x41fde0).

Splash screen:

- CONFIRMED (code 0x42dcc0): bitmap 0x70 in the middle of the desktop, in a window without a border, when 0x449ae4 is set.

Title bar:

- CONFIRMED (code 0x42bbb0): drawn into a bitmap of two bars, inactive above active: a gradient from black to the colour of Windows,
  the text with a shadow, up to three buttons and the icon. Below 24 bits it is dithered with the 8 by 8 table at 0x44dea8. With
  8 bits a pixel the bar of Windows is used.

## Traps

- The last loop of the dither (0x42c3da) moves one pixel on and counts two. The width is a multiple of 4, so when it is no multiple of 8
  each row stops two pixels early. The pointer is not set again for the next row (0x42c31b), so every row starts two pixels further
  to the left than the one above.
