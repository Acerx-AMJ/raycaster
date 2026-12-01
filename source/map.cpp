#include "map.hpp"
#include <cstdio>
#include <cstdlib>

Image loadRaycasterImage(const char *path) {
   Image image = LoadImage(path);

   // could not load the image
   if (!IsImageValid(image)) {
      printf("ERROR: image '%s' is malformed or does not exist.\n", path);
      exit(EXIT_FAILURE);
   }

   Color *data = (Color*)image.data;
   int width = image.width;
   int height = image.height;

   // the renderer can only support cubic textures. It could support rectangular
   // textures but I don't see the point of rendering stretched images.
   if (width != height) {
      printf("ERROR: texture's '%s' height and width must be the same.\n", path);
      exit(EXIT_FAILURE);
   }

   // flip the textures by 90 degrees to improve cache friendliness. since the whole engine
   // is handled vertically, it creates a lot of cache misses. This should help immensely
   for (int x = 0; x < width; ++x) {
      int offset = width * x;
      for (int y = 0; y < x; ++y) {
         std::swap(data[offset + y], data[width * y + x]);
      }
   }
   return image;
}
