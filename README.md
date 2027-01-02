# sa-mp

Reconstructed sources of San Andreas Multiplayer that build into the same files as the released ones, byte for byte.

The goal is to know exactly how SA-MP works, not to make a new client. The code is kept as it was, with its bugs, so that it can be checked against the released files.

SA-MP was made by Kalcor and the SA-MP Team. This is an unofficial reconstruction, partly based on the 0.2x sources, and is not affiliated with them.

| folder | client | server, npc |
| --- | --- | --- |
| `main` | 0.3.DL-R1 | 0.3.DL-R1 |
| `main037` | 0.3.7-R5 | 0.3.7-R3 |

In each of them:

- `saco` - client, `samp.dll`
- `server` - server, `samp-server.exe` and `samp03svr`
- `bot` - npc client, `samp-npc.exe` and `samp-npc`
- `exgui` - server browser, `samp.exe`, builds but is not compared with the original
- `dff` - `kdff` 0.25b, only in `main`

## Windows

Needs:

- Visual Studio .NET 2003
- DirectX 9.0 SDK (April 2005) in `C:\Program Files (x86)\Microsoft DirectX 9.0 SDK (April 2005)`
- Delphi 7 for `exgui` and `dff/Project1`

Open `main/samp.sln` or `main037/samp.sln` and build Release. The files go to the `Release` folder of each project.

The Delphi projects are `exgui/samp.dpr` and `dff/Project1/Project1.dpr`.

`Project1.exe` is the same only if `RenderWareDFF` is compiled last, as it was in the original:

```
cd main\dff\Project1
dcc32 -B Project1.dpr
del RenderWareDFF.dcu
dcc32 Project1.dpr
```

## Linux

The server and the npc client are built with gcc 3.4.6, it is in the container:

```
docker build -t samp docker
docker run --rm -v .:/src samp
```

The files go to `server/samp03svr` and `bot/samp-npc` of both versions.

## Check

```
python match.py
```

It puts the original link time, pdb guid and checksum into the built binaries and compares their sha256 with the released ones:

- `OK` - the same file
- `DIFFERENT` - not the same, nothing is changed
- `not built` - there is no such file

With `OK` the `.map` gets the original link time too, and the `.pdb` the link time, guid and age, so the symbols still load.

## Other branches

| branch | what is in it |
| --- | --- |
| [`0.1b`](../../tree/0.1b) | 0.1b client, server and tools |
| [`0.3.DL-R1`](../../tree/0.3.DL-R1) | the same version as `main`, with `announce`, `arctool2` and the `samp.saa` files |
| [`0.3.7-R5`](../../tree/0.3.7-R5) | the same versions as `main037`, with `announce`, `arctool2` and the `samp.saa` files |
| [`matching`](../../tree/matching) | 0.3.DL-R1 client, ninja build and the scripts that compare it with the original |
| [`dev`](../../tree/dev) | client with fixes and improvements, for Visual Studio 2022 |

`pawno`, `samp_debug` (`launch3`) and `rcon` are in `0.1b`. They need other compilers: Visual C++ 6 for `samp_debug` and `rcon`, Delphi 7 for `pawno`.
