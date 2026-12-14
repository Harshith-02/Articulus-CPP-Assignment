# Articulus | Circle rasterization and curve fitting

Two independent Windows applications extend the supplied Canvas and GLUT starter. The first turns a drag into a discrete contour. The second estimates a circle or ellipse from clicked points.

![Rasterized circle](Screenshots/Raster.png)

## Run the Windows release

From Releases, download Windows-Win32.zip and extract all four files together. Open Raster.exe or Fit.exe on Windows. Keep glut32.dll beside both programs. Run Tests.exe in a terminal to see the numerical checks. Windows supplies OpenGL and GLU.

## Build from source

1. Extract the entire ZIP to a writable directory. Use Visual Studio 2022 or Build Tools 2022 with MSVC v143 x86/x64 and a Windows SDK. The tested SDK was 10.0.26100.0.
2. From a terminal in that directory run `.\Build.cmd`. It rebuilds Release Win32 and runs the numerical checks. Alternatively open Articulus.sln, select Release and Win32, then build the solution. Set Raster or Fit as the startup project.
3. Run `.\Release\Raster.exe` or `.\Release\Fit.exe`. Keep the supplied glut32.dll beside them. The projects copy it automatically. Release builds link the Microsoft C++ runtime statically.

The supplied GLUT import library and DLL target Win32. OpenGL and GLU come from Windows and the SDK. No additional graphics or numerical libraries are needed. The code uses C++11 features under MSVC's default C++14 mode. The solution retains the original solution format and targets v143. Visual Studio 2013 was unavailable for testing.

## Controls

| Application | Action | Effect |
|---|---|---|
| Raster | Left press, drag, release | Set the exact center, preview the radius, then mark nearest points and draw red bounds. A new press clears the old result. |
| Fit | Left click a dot | Toggle selection. Editing removes the old curve. |
| Fit | G | Fit a circle through or near at least three noncollinear points. |
| Fit | E | Fit an ellipse to at least five well-distributed points. |
| Both | C or Esc | C clears the view. Esc closes the program. |

Keys work in either case. The title bar reports invalid fits. Try the [sample selection](Screenshots/Selection.png), then compare the [circle](Screenshots/Circle.png) and [ellipse](Screenshots/Ellipse.png).

## Code guide and limitations

Canvas forwards GLUT events. MyCanvas owns the interaction state and draws floating-point outlines. Raster and Fit compile separate input paths from this shared source. Geometry contains no windowing code. Tests exercises it independently.

A click without a drag clears Raster. The finite grid clips the contour. Very small windows may merge neighboring pixels. The circle refinement is local. Ellipse fitting minimizes algebraic error and rejects non-elliptical solutions. Short arcs and outliers can produce misleading fits. See [geometry notes](Algorithms.md) and [test results](Testing.md).
