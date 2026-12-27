# Runtime symbol index

[Return to the deep dive](../../01-Source-Code-Deep-Dive.md)

Open a chapter and select a file. Each linked type or signature jumps to its definition in the release source. Inline signatures include their enclosing scope for searching. Overloads have separate rows. Where a definition is out of line, its qualified name appears in the implementation file.

| Chapter | Named types | Function definitions |
|---|---:|---:|
| [Runtime, input and sessions](01-Runtime.md) | 18 | 148 |
| [Physics and combat](02-Physics-and-combat.md) | 29 | 105 |
| [Wildlife, Director and navigation](03-Wildlife.md) | 17 | 106 |
| [Heroes, rigs and animation](04-Heroes.md) | 12 | 100 |
| [Graphics and mesh banks](05-Graphics.md) | 21 | 45 |
| [Interface and menus](06-Interface.md) | 23 | 218 |
| [Audio and adaptive music](07-Audio.md) | 24 | 84 |
| **Total** | **144** | **806** |

Coverage includes the C++ implementation under [src](../../src), including private helpers, inline operators, templates, constructors and destructors. Counts are by definition in the source, across conditional branches. Enumerations and local named structs count as types. Forward declarations, imported API declarations, anonymous payloads, lambdas, macro expansions and repeated declarations do not get their own rows. Function signatures omit initializer lists and bodies. Examples and design rationale live in the [source guide](../../01-Source-Code-Deep-Dive.md). See [the shader guide](08-Shaders.md) for the GPU code.
