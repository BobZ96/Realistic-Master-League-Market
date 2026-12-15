# Build the native modules

Six C modules and four Sider loaders from development builds are included. The coaches and valuation candidates previously reproduced the installed DLLs before sanitization. The other four candidates differed in compiled code. This source release uses a synthetic valuation model. Do not expect identical financial outcomes. The six DLLs compile offline. A clean game smoke test is outstanding. Use disposable careers only.

Reference executable FL_2027.exe SHA-256 B95B754394CC03E81C43038FD5DC6A47CA0F00F524694C89859D32FFAC2BE57B. A matching digest identifies the research target only. No compatibility claim for other patches or builds.

## Build on Windows x64

Use Git, Python 3.10+, Zig 0.15.2 and a locally licensed installation matching the SHA-256 in this guide. From this checkout in PowerShell, substituting your own paths, run

```powershell
git clone https://github.com/Matozanato/FootballLife-new-leagues.git ../studio
python -IB build.py ../game/FL_2027.exe ../studio ../zig/zig.exe ../private-build
```

The build requires upstream history for tools/native/fl26savedir.h at commit 46703116d48f50d46e3fe8b540c7587a806c5c43. A shallow checkout may miss the pinned blob. Build into a fresh directory each time. The script checks the exact game hash, resolves local verification bytes marked @LOCAL in the source templates and compiles with Zig cc -shared -target x86_64-windows-gnu -O2 -s -lkernel32. Keep the generated files private. Never copy src templates straight into Sider.

## Verify inputs and outputs

From the project root, check the local inputs in PowerShell.

```powershell
Get-FileHash ../game/FL_2027.exe -Algorithm SHA256
git -C ../studio rev-parse 46703116d48f50d46e3fe8b540c7587a806c5c43:tools/native/fl26savedir.h
../zig/zig.exe version
```

The header blob should be `0814da2167ab8b0b343cc193f8b4ee47d5da981c`. [build.py](../build.py) reads it directly from Git. The destination directory must not exist. If compilation stops partway through, keep that output separate and retry with a fresh destination.

```powershell
Get-ChildItem ../private-build -Filter *.dll | Get-FileHash
Get-ChildItem ../private-build -Filter *.lua
```

Expect one library per row in the [source map](ARCHITECTURE.md) and four generated loaders. Import libraries are build artifacts. Do not upload private build output or install generated C files. Follow [installation](../INSTALLATION.md) only in an isolated test profile.


[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md) · [Known issues](KNOWN_ISSUES.md)
