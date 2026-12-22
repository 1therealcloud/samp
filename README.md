# SA-MP

Reconstructed sources of San Andreas Multiplayer, made through reverse engineering and matching decompilation.

**The main work lives in separate branches**, one for each version or goal.\
Pick the one you need, every branch has its own readme with the layout and build steps.

## Branches

| Branch | Contents |
| --- | --- |
| [`0.3.DL-R1`](../../tree/0.3.DL-R1) | 0.3.DL-R1 sources in the original folder layout. |
| [`0.3.7-R5`](../../tree/0.3.7-R5) | 0.3.7-R5 sources in the original folder layout. |
| [`0.1b`](../../tree/0.1b) | 0.1b client, server and tools. |
| [`matching`](../../tree/matching) | Matching decompilation of the 0.3.DL-R1 client. |
| [`server`](../../tree/server) | 0.3.DL-R1 server, work in progress. |
| `master` | This branch: the client with fixes and improvements, for Visual Studio 2022. |

## Building this branch

Build requirements:

- [Git](https://git-scm.com/install/windows).
- [Visual Studio 2022](https://aka.ms/vs/17/release/vs_community.exe) with the MSVC v141 (VS 2017) toolset and its Windows XP support.
- [Delphi 7](https://altd.embarcadero.com/download/delphi/d7/english/ent/delphi_7_ent_en.iso), only for the server browser and the DFF GUI.

Clone the branch together with the libraries:

```console
git clone --recursive https://github.com/1therealcloud/samp.git
```

Open `sa-mp.sln` in Visual Studio 2022 and build `Release` or `Debug`.\
The client and the C++ tools end up in `build/binaries/Release` or `build/binaries/Debug`.

To build the server browser, open `tools/exgui/samp.dpr` in Delphi 7 and build the project.\
To build the DFF GUI, do the same with `tools/dff/Project1/Project1.dpr`.
