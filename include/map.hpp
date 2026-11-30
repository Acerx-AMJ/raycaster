#pragma once
#include <raylib.h>
#include <vector>

struct Sprite {
   float x, y;
   int texture;
};

struct SpriteOrder {
   float distance;
   int index;
};

struct Level {
   int width, height;
   int floor, ceiling;
   std::vector<std::vector<int>> map;
   std::vector<Sprite> sprites;
   std::vector<Image> textures;
};

Image loadRaycasterImage(const char *path);
