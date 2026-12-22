# SA-MP 0.3.DL-R1, matching

This branch aims for a 1:1 byte-for-byte matching decompilation of the SA-MP 0.3.DL-R1 client.

SHA-256 of the original `samp.dll`:

```text
bccdb297464bd382625635be25585df07a8fa6668bc0015650708e3eb4ffcd4b
```

The code here is kept clean: tricks that exist only to get the same bytes are left out.\
Because of that the built `samp.dll` is very close to the original, but does not have the same hash.

## Tools

| Folder | Contents |
| --- | --- |
| [`tools/build`](tools/build) | Ninja build of `samp.dll`. The paths at the top of `build.cmd` are local, change them first. |
| [`tools/pe-match`](tools/pe-match) | Scripts that compare the build with the original: functions, data, section and object order. |

The compiler is Visual Studio .NET 2003 RTM (13.10.3077). The libraries are Git submodules:

```console
git submodule update --init --recursive
```
