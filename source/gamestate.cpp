#include "gamestate.hpp"

// constants

constexpr int WIDTH = 320;
constexpr int HEIGHT = 240;

constexpr float FOV = 0.7f;
constexpr float MOVE_SPEED = 5.0f;
constexpr float SLIDE_MULTIPLIER = 1.5f;
constexpr float SPRINT_MULTIPLIER = 1.35f;
constexpr float ACCELERATION = 20.0f;
constexpr float DECELERATION = 40.0f;
constexpr float JUMP_RECOVERY = 250.0f;
constexpr float JUMP_HEIGHT = 85.0f;
constexpr float SLIDE_RECOVERY = 50.0f;
constexpr float SLIDE_HEIGHT = -50.0f;
constexpr float HEIGHT_SPEED_CHANGE = 90.0f;
constexpr float SLIDE_TIME = 1.0f;
constexpr float PLAYER_SIZE = 0.33f;

// constructor

GameState::GameState() {
   level = loadLevel("level1");
   initRenderEngine(engine, WIDTH, HEIGHT, level.sprites.size());
   player = level.playerPos;
   direction = level.playerDir;
   velocity = V2();
   DisableCursor();
}

// destructor

GameState::~GameState() {
   cleanRenderEngine(engine);
   EnableCursor();
}

// update game

void GameState::update(float dt, float timerDt) {
   // update controls
   Vector2 delta = GetMouseDelta();

   if (IsKeyPressed(KEY_ESCAPE)) IsCursorHidden() ? EnableCursor() : DisableCursor();
   if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !IsCursorHidden()) DisableCursor();

   if (IsCursorHidden() && (delta.x != 0.0f || delta.y != 0.0f)) {
      pitch = Clamp(pitch - delta.y * 0.2f * MOVE_SPEED, -200.0f, 200.0f);
      direction = Vector2Rotate(direction, delta.x * -0.001f * MOVE_SPEED);
   }

   Vector2 right = {direction.y, -direction.x};
   Vector2 move = {0, 0};
   if (IsKeyDown(KEY_W)) move = Vector2Add(move, direction);
   if (IsKeyDown(KEY_S)) move = Vector2Subtract(move, direction);
   if (IsKeyDown(KEY_D)) move = Vector2Add(move, right);
   if (IsKeyDown(KEY_A)) move = Vector2Subtract(move, right);

   move = Vector2Normalize(move);
   float acceleration = (move.x != 0.0f && move.y != 0.0f ? ACCELERATION : DECELERATION);
   float targetSpeed = MOVE_SPEED * (sliding ? SLIDE_MULTIPLIER : (IsKeyDown(KEY_LEFT_SHIFT) ? SPRINT_MULTIPLIER : 1.0f) + (jump / HEIGHT_SPEED_CHANGE));

   velocity = Vector2MoveTowards(velocity, Vector2Scale(move, targetSpeed), acceleration * dt);
   speed = Vector2Length(velocity);
   Vector2 target = Vector2Scale(velocity, dt);
   Vector2 oldPlayer = player;

   // collision detection
   const float halfSize = PLAYER_SIZE * 0.5f;
   const float epsilon = 0.001f;

   player.y += target.y;
   player.y = Clamp(player.y, halfSize, level.height - halfSize);

   int x0 = Clamp(floorf(player.x - halfSize), 0, level.width);
   int y0 = Clamp(floorf(player.y - halfSize), 0, level.height);
   int x1 = Clamp(floorf(player.x + halfSize) + 1, 0, level.width);
   int y1 = Clamp(floorf(player.y + halfSize) + 1, 0, level.height);

   for (int x = x0; x < x1; ++x) {
      for (int y = y0; y < y1; ++y) {
         if (target.y == 0.0f || level.map[x * level.height + y] == 0 || !CheckCollisionRecs(R4(player - V2(halfSize), V2(PLAYER_SIZE)), R4(x, y, 1, 1))) continue;
         player.y = (target.y > 0.0f ? y - halfSize - epsilon : y + 1.0f + halfSize + epsilon);
      }
   }

   player.x += target.x;
   player.x = Clamp(player.x, halfSize, level.width - halfSize);

   // recalculate the values since the player position has changed
   x0 = Clamp(floorf(player.x - halfSize), 0, level.width);
   y0 = Clamp(floorf(player.y - halfSize), 0, level.height);
   x1 = Clamp(floorf(player.x + halfSize) + 1, 0, level.width);
   y1 = Clamp(floorf(player.y + halfSize) + 1, 0, level.height);

   for (int x = x0; x < x1; ++x) {
      for (int y = y0; y < y1; ++y) {
         if (target.x == 0.0f || level.map[x * level.height + y] == 0 || !CheckCollisionRecs(R4(player - V2(halfSize), V2(PLAYER_SIZE)), R4(x, y, 1, 1))) continue;
         player.x = (target.x > 0.0f ? x - halfSize - epsilon : x + 1.0f + halfSize + epsilon);
      }
   }

   // jumping and sliding
   if (IsKeyPressed(KEY_SPACE) && jump <= 0.0f) jump = JUMP_HEIGHT;
   if (IsKeyDown(KEY_C) && jump <= 0.0f && speed >= 0.5f && !slideCooldown && Vector2Length(Vector2Subtract(player, oldPlayer)) >= dt && IsKeyDown(KEY_W) && !IsKeyDown(KEY_S)) {
      slideTimer += dt;
      slideCooldown = (slideTimer >= SLIDE_TIME);
      jump = SLIDE_HEIGHT;
      sliding = true;
   }
   else {
      sliding = false;
      slideTimer = fmaxf(0.0f, slideTimer - dt);
      if (slideCooldown) {
         slideCooldown = (slideTimer > 0.0f);
      }
   }
   if (jump > 0.0f) jump = fmaxf(0.0f, jump - JUMP_RECOVERY * dt);
   if (jump < 0.0f) jump = fminf(0.0f, jump + SLIDE_RECOVERY * dt);

   // handle raycaster render engine
   updateRenderEngine(engine, level, player, direction, pitch, jump, FOV);
}

// render the game

void GameState::render() {
   renderRenderEngine(engine);
   DrawText(TextFormat("%.2f u/s %d FPS", speed, GetFPS()), 1, 1, 20.0f, WHITE);
}

// change state

State *GameState::change() {
   return nullptr;
}
