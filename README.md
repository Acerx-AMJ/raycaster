# Raycaster
There are two projects in one here - the small C files in the `raycasterc` directory and the C++ version in the `source` and `include` directories.

![Screenshot of the C version](assets/screenshot.png)

For the C version: main.c - regular raycaster, shorter.c - shortened version (movement differs), golf.c - smallest possible raycaster that supports everything shorter.c does.

## Keybinds
- Mouse - look around
- WASD - move around
- Shift - sprint
- C - slide
- Space - jump
- Escape - toggle locked mouse
- F11 - toggle fullscreen

## Building
You can build the C++ version using CMake. It requires [Raylib](https://www.raylib.com/) and [SRUlib](https://github.com/Acerx-AMJ/SRU-Library) to be installed:
```bash
cmake -B build
cmake --build build
```
The executable will be located in `build/raycaster`.

The C version depends on Raylib. Here's an example on how to build on Linux (libraries might differ):
```bash
gcc raycasterc/main.c -o raycaster -O2 -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
```
And the same goes for the shorter and golf version.

## Credits
This project was made by Daniel Vishnevsky and is licensed under MIT License.
