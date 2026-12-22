# SA-MP, dev

The SA-MP client with fixes and improvements, for Visual Studio 2022.

The other versions live in their own branches, see the [list in `master`](../../tree/master#branches).

## Building

Build requirements:

- [Git](https://git-scm.com/install/windows).
- [Visual Studio 2022](https://aka.ms/vs/17/release/vs_community.exe) with the MSVC v141 (VS 2017) toolset and its Windows XP support.
- [Delphi 7](https://altd.embarcadero.com/download/delphi/d7/english/ent/delphi_7_ent_en.iso), only for the server browser and the DFF GUI.

Clone the branch together with the libraries:

```console
git clone --recursive -b dev https://github.com/1therealcloud/samp.git
```

Open `sa-mp.sln` in Visual Studio 2022 and build `Release` or `Debug`.\
The client and the C++ tools end up in `build/binaries/Release` or `build/binaries/Debug`.

To build the server browser, open `tools/exgui/samp.dpr` in Delphi 7 and build the project.\
To build the DFF GUI, do the same with `tools/dff/Project1/Project1.dpr`.
