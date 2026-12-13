# RAMSim - Virtual Memory Management Simulator (C++ / Qt)

Simulates demand paging with six page-replacement algorithms and visualises the
physical frames as chips on an animated 3D RAM module.


## Application Preview

![RAMSim Main Window](screenshots/main-window.png)

## Algorithms
1. FIFO
2. LRU
3. Optimal (Belady's OPT)
4. Clock (Second Chance), with reference-bit LEDs on the 3D chips
5. LFU
6. MRU

## Build (Qt 6 or Qt 5.15, CMake >= 3.16)

    cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x/gcc_64
    cmake --build build
    ./build/RamSim

Windows (MSVC/MinGW): same commands, point CMAKE_PREFIX_PATH at your Qt kit,
or just open CMakeLists.txt in Qt Creator.

## Using it
- Pick an algorithm, a preset or type your own reference string (pages 0-99), set the frame count (1-8).
- Play / Pause / Step with `<` `>`; Speed slider controls the animation.
- 3D view: drag to rotate, mouse wheel to zoom, double-click to reset.
  - Mint glow = hit, red + chip lifting = victim evicted, gold page flying from DISK = page loaded.
- Bottom panels: live stats, fault comparison of all six algorithms on the same workload, and an explanation log.

## Files
- `algorithms.*` - simulation engine (pure logic, no GUI)
- `ram3dwidget.*` - software 3D renderer + animations (QPainter only, no OpenGL needed)
- `comparewidget.*` - bar chart
- `mainwindow.*` - UI and RAM-themed stylesheet
