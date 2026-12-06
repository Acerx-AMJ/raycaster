#include <gamestate.hpp>

constexpr int MIN_WIDTH = 800;
constexpr int MIN_HEIGHT = 600;

int main() {
   SetTraceLogLevel(LOG_ERROR);
   SetConfigFlags(/* FLAG_VSYNC_HINT | */ FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_MAXIMIZED);
   InitWindow(MIN_WIDTH, MIN_HEIGHT, "Raycaster");
   SetWindowMinSize(MIN_WIDTH, MIN_HEIGHT);
   InitAudioDevice();
   SetExitKey(KEY_NULL);

   loadImages();
   State *current = new GameState();

   while (!WindowShouldClose()) {
      if (current->quitState) {
         State *newState = current->change();
         delete current;
         current = newState;
      }

      if (!current) {
         break;
      }

      current->updateStateLogic();
      current->renderStateLogic();
   }
   unloadImages();
   CloseAudioDevice();
   CloseWindow();
}
