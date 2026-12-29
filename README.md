# RakNet

RakNet 2.518 as used by SA-MP 0.3DL: the client side of `samp.dll` and the
server side of `samp-server.exe`. The first commit is the original RakNet 2518
release, the second one is this fork on top of it, so `git show HEAD` is the
whole difference.

The code is rebuilt to compile to the same bytes as the originals with
VS .NET 2003 (cl 13.10.3077):

- client: `/O2 /Ob1 /Oi /GF /EHsc /MT /Zp1 /Gy`
- server: the same without `/Zp1`, with `-D SAMPSRV`

## Client and server

The client and the server are one source tree. Server-only code is under
`#ifdef SAMPSRV`.

Unlike stock RakNet, this RakNet is not stand-alone, because part of the SA-MP
protocol lives in the game code:

- The client encodes every datagram (`DatagramEncryption.h`). The game has to
  call `SetDatagramPort(serverPort)` before it connects. The server answers
  with `ID_AUTH_KEY`, and the game has to send back the reply.
- A `SAMPSRV` build needs these from the server code: the server.cfg limits
  (`GetMessageHoleLimit`, `GetMessagesLimit`, `GetAcksLimit`, `GetPlayerTimeout`,
  `GetUseConnectionCookies`, `GetConnectionCookieLogging`, `GetMinConnectionTime`),
  `logprintf`, `_uiRndSrvCookieKey`, `_uiRndSrvChallenge`, `AuthKeyTable`,
  `CheckAuthKeyReply` and `ProcessQueryPacket`. It also has to call
  `SetDatagramPort(port)` before it starts, that is the key of the datagrams.
  `Samples/Handshake/server.cpp` is a complete example.

## Build

CMake builds two libraries: `RakNet` (client) and `RakNetServer`
(`SAMPSRV`).

### MSVC x86

```
cmake -S . -B build -A Win32
cmake --build build --config Release
```

### Linux GCC x86

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="-m32"
cmake --build build -j$(nproc)
```

## Samples

| Sample | Description |
|---|---|
| Handshake | SA-MP 0.3DL client and server: connect, handshake, then idle. The auth key table is taken from `samp-server.exe` |
| Query | SA-MP UDP query server and client |
| RCON | SA-MP UDP RCON server and client |
| BigPacketTest | Sends a 1 MB packet to test packet splitting |
| BitStream | Reading and writing native types with BitStream |
| DroppedConnectionTest | Behavior when a connection is dropped |
| ReliableOrderedTest | Reliable ordered packet delivery |
| RPC | Remote procedure calls |

The Handshake, Query and RCON servers link `RakNetServer`. The Query and RCON
servers take their server code from `Samples/Common/ServerHooks.cpp`.
