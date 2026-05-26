# dds2png

DDS-to-PNG batch converter. Recursively converts DDS texture files to PNG using DirectXTex.

Supports all DDS formats: uncompressed, BC1-BC7 (DXT1-5, BC4/BC5/BC6H/BC7), and floating-point formats.

## Prerequisites

- Windows 10+
- [vcpkg](https://github.com/microsoft/vcpkg) with `directxtex` installed
- Visual Studio 2022 (or Build Tools) with C++ workload

### Install dependencies

```powershell
vcpkg install directxtex --triplet x64-windows
```

## Build

```powershell
cd DDS2PNG
cmake -B build -DCMAKE_TOOLCHAIN_FILE=<vcpkg-root>/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

Example (vcpkg at `C:\vcpkg\vcpkg`):

```powershell
cmake -B build -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build build --config Release
```

Binary: `build\Release\dds2png.exe`.

## Usage

```
dds2png <paths...> [--output <dir>] [--overwrite] [--quiet]

  paths       DDS files or directories (recursively scanned)
  --output    Output directory; preserves folder structure from input dirs
  --overwrite Overwrite existing PNG files instead of skipping
  --quiet     Suppress per-file output, only print errors
```

## Examples

### Single file

```powershell
dds2png texture.dds
```

Converts `texture.dds` → `texture.png` (same directory).

### Multiple files

```powershell
dds2png a.dds b.dds c.dds
```

### Shell globbing

```powershell
dds2png *.dds
dds2png .\textures\*\*.dds
```

Shell expands wildcards before `dds2png` sees them — no `--glob` flag needed.

### Recursively convert a folder in-place

```powershell
dds2png ./assets/
```

Walks `./assets/` recursively, converts every `.dds` to `.png` alongside the source file.

### Output to a separate directory (preserves structure)

```powershell
dds2png ./assets/ --output ./pngs/
```

```
assets/
  ui/
    button.dds    →  pngs/ui/button.png
    panel.dds     →  pngs/ui/panel.png
  chars/
    hero.dds      →  pngs/chars/hero.png
```

For individual files, the filename goes directly into the output directory:

```powershell
dds2png hero.dds --output ./pngs/
# → pngs/hero.png
```

### Force overwrite

```powershell
dds2png ./assets/ --output ./pngs/ --overwrite
```

Without `--overwrite`, existing PNGs are skipped.

### Silent mode (errors only)

```powershell
dds2png ./assets/ --quiet
```

Useful for scripting. Exit code 0 on success, 1 if any file failed.

## Supported formats

All DDS formats readable by DirectXTex:

| Category | Formats |
|---|---|
| Uncompressed | R8G8B8A8, B8G8R8A8, R16G16B16A16_FLOAT, R32_FLOAT, ... |
| BC1-BC3 | DXT1, DXT3, DXT5 (all sRGB variants) |
| BC4-BC5 | ATI1/ATI2, BC4 signed/unsigned, BC5 signed/unsigned |
| BC6H | BC6H unsigned/signed (HDR) |
| BC7 | BC7 UNORM, sRGB |

## Error handling

- Corrupt/unreadable DDS files print an error and are skipped — remaining files still convert
- Missing output directories are created automatically
- Empty input directories produce no output (no error)
- Non-`.dds` files in directories are silently ignored

## License

MIT
