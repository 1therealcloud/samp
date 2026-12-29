# SA-MP 0.3.7-R5

Reconstructed sources of the SA-MP 0.3.7-R5 client and of the 0.3.7-R3 server it plays on, made through reverse engineering and matching decompilation.

The code is reconstructed from the original binaries.\
The 0.2x sources serve as reference material for names, organization and some code.\
The folders follow the layout of the original source tree.

## Layout

| Folder | Contents |
| --- | --- |
| [`saco`](saco) | The client, `samp.dll`. DXUT and Detours are inside. |
| [`server`](server) | The 0.3.7-R3 server, `samp-server.exe` and `samp03svr`. AMX and SQLite are inside. |
| [`bot`](bot) | The 0.3.7-R3 NPC client, `samp-npc.exe` and `samp-npc`. |
| [`exgui`](exgui) | Server browser and game launcher, `samp.exe` (Delphi). |
| [`announce`](announce) | `announce.exe`, announces a server to the master list. |
| [`arctool2`](arctool2) | Builds and verifies SA-MP archives. |
| [`archive`](archive) | Game files packed into `samp.saa`, with the archive keys. |
| [`raknet`](raknet) | RakNet with the SA-MP changes. |
| [`bass`](bass) | BASS 2.4.7. |
| [`curl`](curl) | libcurl, not used by this version. |
| [`lzma`](lzma) | Files used from the LZMA SDK 16.04. |
| [`ttmath`](ttmath) | TTMath. |

## Building

Build requirements:

- [Visual Studio .NET 2003 RTM](https://archive.org/details/microsoft-visual-studio-.-net-2003-professional-disc-1).
- [DirectX 9.0 SDK, April 2005](https://web.archive.org/web/20111118175754/https://download.microsoft.com/download/a/c/d/acdfb557-266f-4af4-8673-6ab8009b4ddd/dxsdk_apr2005.exe).
- [Delphi 7](https://altd.embarcadero.com/download/delphi/d7/english/ent/delphi_7_ent_en.iso), only for the server browser.

Open `samp.sln` in Visual Studio .NET 2003 and build `Release` or `Debug`.\
Each project writes to its own `Release` or `Debug` folder, the client is `saco/Release/samp.dll`.

`saco.vcproj` expects the DirectX SDK in `C:\Program Files (x86)\Microsoft DirectX 9.0 SDK (April 2005)`.\
Change the include and library directories of the project if it is installed elsewhere.

The linux server and NPC client are built with gcc 3.4.6: run `make` in `server` or `bot`.

To build the server browser, open `exgui/samp.dpr` in Delphi 7 and build the project.
