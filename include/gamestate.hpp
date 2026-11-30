#pragma once
#include <SRU/util.hpp>
#include "map.hpp"
#include "state.hpp"

struct GameState: public State {
   GameState();
   ~GameState();

   // state functions

   void update(float dt, float timerDt) override;
   void screenSizeChanged(int width, int height) override;
   void render() override;
   State *change() override;

   // members

   Level level;
   Image canvas;
   Texture canvasTexture;
   Color *pixels = nullptr;
   std::vector<float> zbuffer;
   std::vector<SpriteOrder> spriteOrder;

   float pitch = 0.0f;
   float jump = 0.0f;
   float slideTimer = 0.0f;
   float speed = 0.0f;
   bool sliding = false;
   bool slideCooldown = false;

   Vector2 player = V2();
   Vector2 velocity = V2();
   Vector2 direction = V2();
   Vector2 plane = V2();
};
