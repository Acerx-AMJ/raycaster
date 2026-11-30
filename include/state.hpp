#pragma once

struct State {
   State() = default;
   virtual ~State() = default;

   // virtual functions

   virtual void update(float dt, float timerDt) = 0; // called every frame
   virtual void screenSizeChanged(int width, int height) {}; // called whenever the screen size changes
   virtual void render() = 0; // called every frame after update
   virtual State *change() = 0; // called after quitting the state

   // built-in functions

   void updateStateLogic();
   void renderStateLogic();

   // members

   int lastWidth = 0;
   int lastHeight = 0;
   bool quitState = false;
};
