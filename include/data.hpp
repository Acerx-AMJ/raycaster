#pragma once
#include <cstdint>
#include <raylib.h>
#include <vector>
#include <string>

struct RaycasterImage {
   Image image;
   int width;
   int height;
   bool directional;
   bool sprite;
   bool transparent;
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
   // basic properties
   int width = 0, height = 0;
   int floor = 0, ceiling = 0;
   Vector2 playerPos {0,0}, playerDir {0,0};
   std::vector<int> map;
   std::vector<Sprite> sprites;

   // visual effects
   uint32_t fog = 0xFF000000;
   float fogStart = 0.0f, fogEnd = 1.0f;
   bool fogEnabled = false;
};

void loadImages();
void unloadImages();
const RaycasterImage &getImage(int i);

void loadLevel(Level &level, const std::string &name);
