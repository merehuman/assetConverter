# assetConverter

Command-line tool for converting graphics assets (textures, font metrics, glTF-based meshes and animation data) into serialized **protobuf** payloads (`.proto.azul` outputs).

## Requirements

- **Windows**
- **Visual Studio** with the MSVC toolset used by the solution (see `Converter.sln` / `Converter.vcxproj`)

## Build

Open `Converter.sln` in Visual Studio and build the **Converter** project (Debug or Release as needed). The executable is produced according to your active configuration and platform.

## Usage

Run with no arguments to enter **interactive** mode. You can also pass a single command (same tokens as below), or use **`batch`** to run many commands from a file and exit.

```text
assetconverter --help
assetconverter --version
assetconverter batch path\to\jobs.txt
```

Input paths may be relative to the current directory, absolute, or—when built with `SOLUTION_DIR`—resolved under the solution’s `Data\` or `OriginalData\` folders.

### Commands

| Command | Purpose |
|--------|---------|
| `texture <png\|tga\|glb> <input> <output-basename>` | Texture conversion |
| `xml <input> <output-basename>` | Font metrics (XML) |
| `mesh`, `joint`, `skin`, `skeleton`, `hierarchy`, `anim` | glTF / GLB-derived assets |
| `sprite-mesh` | Built-in sprite quad mesh |
| `export-json <glb> <output-json>` | Extract embedded JSON from a `.glb` |
| `batch <file>` | One command per line; `#` starts a comment |
| `help [command]` | Help for a specific command |

Per-command usage: `assetconverter help <command>`.

### Exit codes

| Code | Meaning |
|------|--------|
| `0` | Success |
| `1` | Invalid usage or conversion failure |

Errors are written to **stderr**.

## Repository layout (authorship)

The following directories contain **original code** written for this project:

- **`File/`** — file I/O helpers  
- **`Math/`** — math types and utilities  
- **`Protobuf/`** — asset `.proto` schemas and the project’s generated / supporting protobuf sources  

The **`Converter/`** application and remaining folders integrate those modules with parsers, the build, and third-party runtimes (see below).

## Third-party components

Bundled or linked libraries used at build time include **tinygltf** (glTF), **pugixml** (XML), and the **Protocol Buffers** C++ **runtime** (distinct from the custom schemas under `Protobuf/`). Check each vendor’s license in-tree for redistribution requirements.

---

Copyright © 2026 Jessa Gillespie. All rights reserved.
