#pragma once
#include "data.hpp"

struct HitWallInfo {
   constexpr HitWallInfo(int x, int y, int i, int side, float wallDist, float perpDist)
      : x(x), y(y), i(i), side(side), wallDist(wallDist), perpDist(perpDist) {}

   int x, y, i, side;
   float wallDist, perpDist;
};

struct RenderEngine {
   int width = 0;
   int height = 0;
   Texture canvasTexture;
   std::vector<HitWallInfo> hit;
   std::vector<uint32_t> pixels;
   std::vector<float> zbuffer;
   std::vector<SpriteOrder> spriteOrder;
};

void initRenderEngine(RenderEngine &data, int width, int height, size_t spriteCount);
void cleanRenderEngine(RenderEngine &data);

void updateRenderEngine(RenderEngine &data, const Level &level, Vector2 player, Vector2 direction, float pitch, float jump, float fov);
void renderRenderEngine(const RenderEngine &data);

size_t getImageCount();
const RcImage &getImage(int i);
void pushImage(RcImage image);
void unloadImages();
