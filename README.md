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
  `CheckAuthKeyReply`, `DecodeDatagram` and `ProcessQueryPacket`.
  `Samples/Handshake/server.cpp` is a complete example.

## Build

CMake builds two libraries: `RakNet` (client) and `RakNetServer`
(`SAMPSRV`).

### Linux

Use a native GCC or Clang toolchain:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

For a cross-build, specify the target compiler. For example, on Debian with
`g++-aarch64-linux-gnu` installed:

```sh
cmake -S . -B build/linux-arm64 -DCMAKE_SYSTEM_NAME=Linux \
  -DCMAKE_CXX_COMPILER=aarch64-linux-gnu-g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux-arm64 --parallel
```

Use `i686-linux-gnu-g++` for x86 or `arm-linux-gnueabihf-g++` for ARMv7 hard-float.

### Windows

Use a separate build directory per architecture. Visual Studio 2022 accepts
`Win32`, `x64`, or `ARM64` when the corresponding C++ tools are installed.

```powershell
cmake -S . -B build/win32 -G "Visual Studio 17 2022" -A Win32
cmake --build build/win32 --config Release --parallel
```

### Android

For a native build in Termux:

```sh
pkg install clang cmake make
cmake -S . -B build/termux -DCMAKE_BUILD_TYPE=Release
cmake --build build/termux --parallel
```

To cross-compile against the Android NDK, set `ANDROID_NDK_HOME` to the NDK
directory and choose `arm64-v8a`, `armeabi-v7a`, `x86`, or `x86_64`.

```sh
cmake -S . -B build/android-arm64 \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-21 \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/android-arm64 --parallel
```

Use a separate build directory for each ABI. The static library is built with
position-independent code on Unix targets, including Android.

## Samples

Desktop native builds include the samples by default. For a library-only build,
configure with `-DRAKNET_BUILD_SAMPLES=OFF`. Android and cross-builds default to
OFF.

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
