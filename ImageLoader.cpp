#include "ImageLoader.h"
#ifndef GAV_IMAGE_FALLBACK
#include <SDL_image.h>
SDL_Surface *GavLoadImage(const char *path) {
  return IMG_Load(path);
}
#else
#include <png.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <csetjmp>
#include <jpeglib.h>

namespace {
SDL_Surface *loadPNG(const char *path) {
  png_image image = {};
  image.version = PNG_IMAGE_VERSION;
  if (!png_image_begin_read_from_file(&image, path))
    return NULL;
  image.format = PNG_FORMAT_RGBA;
  unsigned char *pixels = static_cast<unsigned char *>(std::malloc(PNG_IMAGE_SIZE(image)));
  if (!pixels) {
    png_image_free(&image);
    return NULL;
  }
  if (!png_image_finish_read(&image, NULL, pixels, 0, NULL)) {
    std::free(pixels);
    png_image_free(&image);
    return NULL;
  }
  SDL_Surface *surface =
    SDL_CreateRGBSurfaceWithFormat(0, image.width, image.height, 32, SDL_PIXELFORMAT_RGBA32);
  if (surface)
    for (unsigned y = 0; y < image.height; ++y)
      std::memcpy(static_cast<unsigned char *>(surface->pixels) + y * surface->pitch,
                  pixels + y * image.width * 4, image.width * 4);
  std::free(pixels);
  png_image_free(&image);
  return surface;
}
struct JPEGError {
  jpeg_error_mgr manager;
  std::jmp_buf recovery;
};
void jpegError(j_common_ptr decoder) {
  JPEGError *error = reinterpret_cast<JPEGError *>(decoder->err);
  std::longjmp(error->recovery, 1);
}
SDL_Surface *loadJPEG(const char *path) {
  FILE *file = std::fopen(path, "rb");
  if (!file)
    return NULL;
  jpeg_decompress_struct decoder = {};
  JPEGError error;
  decoder.err = jpeg_std_error(&error.manager);
  error.manager.error_exit = jpegError;
  // Heap storage survives longjmp even when the decoder fails mid-scanline.
  SDL_Surface **surface = static_cast<SDL_Surface **>(std::calloc(1, sizeof(SDL_Surface *)));
  if (!surface) {
    std::fclose(file);
    return NULL;
  }
  if (setjmp(error.recovery)) {
    SDL_FreeSurface(*surface);
    std::free(surface);
    jpeg_destroy_decompress(&decoder);
    std::fclose(file);
    return NULL;
  }
  jpeg_create_decompress(&decoder);
  jpeg_stdio_src(&decoder, file);
  jpeg_read_header(&decoder, TRUE);
  decoder.out_color_space = JCS_RGB;
  jpeg_start_decompress(&decoder);
  *surface = SDL_CreateRGBSurfaceWithFormat(0, decoder.output_width, decoder.output_height, 24,
                                            SDL_PIXELFORMAT_RGB24);
  if (*surface)
    while (decoder.output_scanline < decoder.output_height) {
      JSAMPROW row = static_cast<unsigned char *>((*surface)->pixels) +
                     decoder.output_scanline * (*surface)->pitch;
      jpeg_read_scanlines(&decoder, &row, 1);
    }
  if (*surface)
    jpeg_finish_decompress(&decoder);
  SDL_Surface *result = *surface;
  std::free(surface);
  jpeg_destroy_decompress(&decoder);
  std::fclose(file);
  return result;
}
} // namespace
SDL_Surface *GavLoadImage(const char *path) {
  FILE *file = std::fopen(path, "rb");
  if (!file)
    return NULL;
  unsigned char signature[8] = {};
  size_t count = std::fread(signature, 1, 8, file);
  std::fclose(file);
  if (count >= 8 && png_sig_cmp(signature, 0, 8) == 0)
    return loadPNG(path);
  if (count >= 2 && signature[0] == 0xff && signature[1] == 0xd8)
    return loadJPEG(path);
  return SDL_LoadBMP(path);
}
#endif
