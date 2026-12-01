#pragma once
#include <raylib.h>
#include <vector>

struct RaycasterImage {
   Image image;
   int width;
   int height;
   bool directional;
};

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
   std::vector<RaycasterImage> textures;
};

constexpr int SIZE_AUTO = -1;

RaycasterImage loadRaycasterImage(const char *path, int width = SIZE_AUTO, int height = SIZE_AUTO, bool directional = false);
