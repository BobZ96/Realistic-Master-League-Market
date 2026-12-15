# Build the native modules

Six C modules and four Sider loaders from development builds are included. The coaches and valuation candidates previously reproduced the installed DLLs before sanitization. The other four candidates differed in compiled code. This source release uses a synthetic valuation model. Do not expect identical financial outcomes. The six DLLs compile offline. A clean game smoke test is outstanding. Use disposable careers only.

Reference executable FL_2027.exe SHA-256 B95B754394CC03E81C43038FD5DC6A47CA0F00F524694C89859D32FFAC2BE57B. A matching digest identifies the research target only. No compatibility claim for other patches or builds.

## Build on Windows x64

Use Git, Python 3.10+, Zig 0.15.2 and a locally licensed installation matching the SHA-256 in this guide. From this checkout in PowerShell, substituting your own paths, run

```powershell
git clone --config core.longpaths=true https://github.com/Matozanato/FootballLife-new-leagues.git ../studio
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


## Reproduce and interpret the checksums

Run from the checkout root. The builder resolves src relative to the current directory. A missing src error can leave a partial output folder. Switch to the checkout root and choose a new destination before retrying.

Two independent output directories built from [the published sources](https://github.com/BobZ96/Realistic-Master-League-Market/tree/4236937549ac7c2ce06071fdd37f0448dedfeaa8) with Zig 0.15.2 on Windows x64 produced identical hashes for all six libraries. The final column compares those outputs to the older private development reference. A matching public rebuild and a matching private reference are separate checks.

| Library | Public source rebuild SHA-256 | Matches private reference |
|---|---|---|
| fl26economia.dll | `d025fc05e270f88e13da2606ff6e62faefd9fe16c0a130e0e2eea60f5d6175dc` | No |
| fl26jogador.dll | `5e8e0bae9d9e9bed91f1f717bb4fbace259603f9f4ebea76ea65dfcb2c2ea104` | No |
| fl26mercado.dll | `303c7b559b4f11f9f9f8b2478e4caff6fb73270f7bb94b08dfd202ba76e6b47a` | No |
| fl26renova.dll | `d2e891313592c38296a09554232e18be12bc2f5f96b23ccdd601124b5353c682` | No |
| fl26tecnicos.dll | `e65a73587d7f3bca956b5a8e434f54e3f0d98cd0d4b433dfbf8646fb98954416` | Yes |
| fl26valor.dll | `dfbfdbb855ceda099d1ebf86dd75f0d13b6e08999c0bfcd2fa7537c3c3225834` | No |

The valuation candidate matched before the calibration data was replaced. The published synthetic model changes that comparison. Four other differences predate sanitization. Reproducing them consistently does not explain those differences or establish equivalent game behavior. Keep each output set together. Hashes are diagnostic evidence for these inputs, not an approval for production use.

[Market home](../README.md) · [Features](../FEATURES.md) · [Testing](TESTING.md) · [Known issues](KNOWN_ISSUES.md)
