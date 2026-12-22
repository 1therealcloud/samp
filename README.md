# SA-MP 0.1b

Reconstructed sources of SA-MP 0.1b: the client, the server and the tools around them.

The code is reconstructed from the original binaries.\
The later 0.2x sources serve as reference material for names, organization and some code.

## Layout

| Folder | Output | Contents |
| --- | --- | --- |
| [`saco`](saco) | `samp.dll` | The client. |
| [`server`](server) | `samp-server.exe`, `samp01b` | The server, with the Pawn AMX inside. |
| [`exgui`](exgui) | `samp.exe` | Server browser and game launcher (Delphi). |
| [`pawno`](pawno) | `pawno.exe` | Pawn script editor (Delphi), SynEdit is inside. |
| [`launch3`](launch3) | `samp_debug.exe` | Game launcher with DLL injection. |
| [`remoteac`](remoteac) | `LOADSCV.txd` | Remote process anti-cheat module, a DLL with a disguised name. |
| [`rcon`](rcon) | `rcon.exe` | Console client for remote server administration. |
| [`announce`](announce) | `announce.exe` | Announces a server to the master list. |
| [`arctool`](arctool) | `arctool.exe` | Builds and verifies SA-MP archives. |
| [`archive`](archive) | `samp.saa` | Game files and the script that packs them. |
| [`raknet`](raknet) | | RakNet with the SA-MP changes. |

## Building on Windows

Build requirements:

- Visual C++ 6.0 with Service Pack 6.
- DirectX 9.0 SDK, Summer 2004.
- [Delphi 7](https://altd.embarcadero.com/download/delphi/d7/english/ent/delphi_7_ent_en.iso), only for the server browser and Pawno.

Open `samp.dsw` in Visual C++ 6.0 and build `Win32 Release`.\
Each project writes to its own `Release` folder.

`saco.dsp` expects the DirectX SDK in `C:\Program Files (x86)\Microsoft DirectX 9.0 SDK (Summer 2004)`.\
Change the paths in the project settings if it is installed elsewhere.

To build the server browser, open `exgui/samp.dpr` in Delphi 7 and build the project.\
To build Pawno, do the same with `pawno/pawno.dpr`.

## Building on Linux

The server and `announce` have makefiles. The code is 32-bit and was written for GCC of that time.

```console
make -C server
make -C announce
```
