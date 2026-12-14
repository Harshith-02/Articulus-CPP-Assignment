# Verification | 14 December 2026

Environment: Windows, Visual Studio 2022 Build Tools 17.14, v143, SDK 10.0.26100.0, Release Win32. The supplied starter built and launched with toolset and SDK overrides. The three solution targets subsequently built with warning level 4.

## Numerical checks

Run Release\Tests.exe to repeat the 22 checks. All passed. The executable returns a nonzero status on failure. Exact checks use an absolute tolerance of 1e-8.

| Cases | Expected and observed |
|---|---|
| Grid, misses, distance | 400 round trips, correct margins, distant clicks rejected, 3-4-5 distance |
| Raster | Eight neighbors for radius one, bounds 1 and sqrt(2), three at the corner, four for a small circle between four nodes, empty for zero or oversized radius |
| Circle | Exact and three-point fits recovered. A 0.1 perturbation kept radius error below 0.05 and center error below 0.08. Collinear, insufficient and infinite inputs failed safely. |
| Ellipse | Horizontal, vertical, rotated, nearly circular and 70:1 shapes recovered. Five points on a circle gave equal axes. Collinear, coincident, insufficient and parabolic samples were rejected. |

## Window checks

Sent native Windows input messages to each running executable and captured the client area. The [initial grid](Screenshots/Grid.png) and cleared view produced identical PNG hashes. Dragging from (337,237) to (492,237) produced the [preview](Screenshots/Preview.png) and [final contour](Screenshots/Raster.png). A second circle near the corner remained circular after [resizing to 698 by 414](Screenshots/Resize.png).

G on an empty selection changed the window title. Eight selected points remained visible through the circle and ellipse operations. Clicking one additional point twice removed it. C cleared the selection and Esc closed each program. This was an automated window exercise with visual inspection. Physical mouse use, other GPUs and Visual Studio 2013 remain untested.
