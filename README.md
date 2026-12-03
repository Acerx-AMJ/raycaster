# Raycaster
There are three variants - the original single-file raycaster written in C [(main.c)](main.c), really short version [(shorter.c)](shorter.c) and the C++ rewrite with more features.

![Screenshot of the C version](assets/screenshot.png)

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
gcc main.c -o raycaster -O2 -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
```
And the same goes for the shorter version.

## Credits
This project was made by Daniel Vishnevsky and is licensed under MIT License.
