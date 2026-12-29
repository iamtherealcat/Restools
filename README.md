# Restools

[**Watch the showcase on Streamable**](https://streamable.com/da8v2t)

![Restools interface on the Code Engine background](docs/preview.jpg)

Rotate the character, compare overlays, then switch to a weapon or a landscape in the same 3D viewport. The eight pages use local sample data. Settings last until you close the window.

| Character | Weapon | Weather | Themes |
| --- | --- | --- | --- |
| ![Character and overlays](docs/preview.png) | ![Weapon materials](docs/weapon.png) | ![Lighting and weather](docs/world.png) | ![Theme settings](docs/themes.png) |

## Try it

- **Ctrl + K** opens search. **Insert** hides or restores the menu. **Escape** dismisses a popup.
- In the character preview, drag to rotate, scroll to zoom and move labels around the figure. Drag the comparison slider to see the difference.
- Switch to the weapon preview to explore four textures, four materials and eight particle effects.
- In the world view, change the time of day and add rain, snow or fog.
- Click the profile in the lower left to explore five themes, window sizing and the simulated marketplace.

This standalone Dear ImGui interface uses C++20 and DirectX 11 on Windows. It runs independently of games and online services.

## Build on Windows

1. Download the entire repository and extract the ZIP, or clone the repository.
2. Open [Restools.sln](Restools.sln) in Visual Studio 2026 with **Desktop development with C++** and a Windows SDK installed.
3. Select **Release | x64** and press **Ctrl+F5**. The build embeds its fonts, shaders and artwork in `bin/Release/Restools.exe`.

From PowerShell in the repository root, `.\build.ps1 -Test` builds the solution and runs 6,000 frames of offline input tests. CMake is also supported.

```powershell
cmake -S . -B build/cmake -A x64
cmake --build build/cmake --config Release
```

## Source layout

Open [gui.cpp](framework/gui.cpp) for the interface or [main.cpp](framework/main.cpp) for the Windows host. The [Visual Studio project](framework/Restools.vcxproj) groups [headers](framework/headers), [helpers](framework/helpers), [widgets](framework/widgets), [settings](framework/settings), [resources](framework/data) and [input tests](framework/tests). The [property sheet](framework/settings/Project.props) defines the build paths. [Dear ImGui](thirdparty/imgui) is included.

See the [page model](framework/settings/model.cpp), [preview](framework/helpers/preview.cpp), [3D stage](framework/helpers/stage.cpp) and [skin editor](framework/helpers/skin_editor.cpp). The animated models live in [data](framework/data).

## Credits

Original interface design by **Rezdesign**. Independent UI recreation by **Code Engine**. This project is unaffiliated with Valve or Rezdesign. See [third-party licenses](LICENSES.md).
