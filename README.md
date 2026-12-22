# SA-MP 0.3.DL-R1 server

This branch reimplements the SA-MP 0.3.DL-R1 server through reverse engineering.

The server is reconstructed from the original binaries.\
The 0.2x sources serve as reference material for names, organization and some code.

## Status

Work in progress, the server is not complete yet. What is there so far:

- RakNet startup, server queries and RCON.
- Game modes, filterscripts and plugins.
- Joining with a 0.3.DL client and player slots.
- A part of the player natives and RPCs.

## Layout

| Folder | Contents |
| --- | --- |
| [`server`](server) | The server: `samp_server.exe` on Windows, `samp03svr` on Linux. |
| [`tools/announce`](tools/announce) | Announces a server to the master list. |
| [`tools/plugin-sdk`](tools/plugin-sdk) | Server plugin SDK. |
| [`docker`](docker) | Linux build with GCC 3.4. |
| [`source`](source) | The client, the server shares a few files with it. |

## Building

Initialize the dependencies first:

```console
git submodule update --init --recursive
```

### Windows

Open `sa-mp.sln` in [Visual Studio .NET 2003 RTM](https://archive.org/details/microsoft-visual-studio-.-net-2003-professional-disc-1) and build the `server` project.

### Linux

The Linux build runs in a Docker container with GCC 3.4, so it works on Windows too.\
Run the script from the folder where the binaries should appear:

```console
docker\build.cmd
```

or

```console
sh docker/build.sh
```

It builds `samp03svr` and `announce`.
