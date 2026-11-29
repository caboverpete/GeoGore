# Guts Death (Geode mod, Windows)

When you die, you explode into flesh chunks, intestines, bones and blood.

## Option A: build on GitHub (no compiler needed)

1. Push this folder to a GitHub repo.
2. Actions tab → "Build Geode Mod" runs automatically.
3. Download the artifact → `mikemay.guts-death.geode`.
4. Copy it to `...\Geometry Dash\geode\mods\` and launch GD (with Geode installed).

## Option B: build locally on Windows

Needs Visual Studio 2022 (Desktop C++ workload), CMake, Git.

```bat
winget install GeodeSDK.GeodeCLI
geode sdk install
geode sdk install-binaries
geode profile add        :: point it at GeometryDash.exe
cd guts-death
geode build
```

`geode build` installs the .geode into your mods folder.

## If it complains about versions

Set `"geode"` in mod.json to what `geode sdk version` prints, and `"gd"` → `"win"` to your GD version.

## Settings (Geode mod menu in-game)

- **Enabled**
- **Gore Amount** — 0.2x to 4x
