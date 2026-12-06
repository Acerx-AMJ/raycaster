#pragma once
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
   int width, height;
   int floor, ceiling;
   Vector2 playerPos, playerDir;
   std::vector<int> map;
   std::vector<Sprite> sprites;
};

void loadImages();
void unloadImages();
const RaycasterImage &getImage(int i);

void loadLevel(Level &level, const std::string &name);
