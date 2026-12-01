#pragma once
#include "map.hpp"

struct RenderEngine {
   Image canvas;
   Texture canvasTexture;
   Color *pixels = nullptr;
   std::vector<float> zbuffer;
   std::vector<SpriteOrder> spriteOrder;
};

void initRenderEngine(RenderEngine &data, int width, int height, size_t spriteCount);
void cleanRenderEngine(RenderEngine &data);

void updateRenderEngine(RenderEngine &data, const Level &level, Vector2 player, Vector2 direction, Vector2 plane, float pitch, float jump, float fov);
void renderRenderEngine(const RenderEngine &data);
