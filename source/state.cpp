#include "state.hpp"
#include <cmath>
#include <raylib.h>

constexpr float MAX_DT = 0.25f;

void State::updateStateLogic() {
   if (IsKeyPressed(KEY_F11)) {
      ToggleBorderlessWindowed();
   }

   int width = GetScreenWidth();
   int height = GetScreenHeight();

   if (width != lastWidth || height != lastHeight) {
      lastWidth = width;
      lastHeight = height;
      screenSizeChanged(width, height);
   }

   float realDt = GetFrameTime();
   float dt = fminf(realDt, MAX_DT);
   update(realDt, dt);
}

void State::renderStateLogic() {
   BeginDrawing();
      ClearBackground(BLACK);
      render();
   EndDrawing();
}
