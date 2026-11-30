// Inject a provider metadata allocation failure into real upstream libass code.
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static bool failure_enabled, font_allocated;
static unsigned failed_allocations, destroyed;
static void *font_data;
static void *ownership_calloc(size_t count, size_t size);

#define calloc ownership_calloc
#include "ass_fontselect.c"
#undef calloc

static void *ownership_calloc(size_t count, size_t size) {
  if (failure_enabled && font_allocated && size == sizeof(char *)) {
    ++failed_allocations;
    return NULL;
  }
  void *data = calloc(count, size);
  if (failure_enabled && count == 1 && size == sizeof(FontDataFT) && data) {
    assert(!font_allocated);
    font_allocated = true;
    font_data = data;
  }
  return data;
}

static void tracked_destroy(void *data) {
  assert(data == font_data);
  ++destroyed;
  destroy_font_ft(data);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  FILE *file = fopen(argv[1], "rb");
  assert(file && !fseek(file, 0, SEEK_END));
  long length = ftell(file);
  assert(length > 0 && length < 16 * 1024 * 1024);
  rewind(file);
  char *bytes = malloc((size_t)length);
  assert(bytes && fread(bytes, 1, (size_t)length, file) == (size_t)length);
  fclose(file);
  ASS_Library *library = ass_library_init();
  assert(library);
  ass_add_font(library, "fixture.ttf", bytes, (int)length);
  free(bytes);
  FT_Library freetype;
  assert(!FT_Init_FreeType(&freetype));
  ASS_FontSelector selector = {0};
  selector.library = library;
  selector.ftlibrary = freetype;
  selector.alloc_font = 1;
  selector.font_infos = calloc(1, sizeof(ASS_FontInfo));
  assert(selector.font_infos);
  ASS_FontProvider provider = {0};
  provider.parent = &selector;
  provider.funcs = ft_funcs;
  provider.funcs.destroy_font = tracked_destroy;
  failure_enabled = true;
  process_fontdata(&provider, 0);
  failure_enabled = false;
  assert(font_allocated && failed_allocations == 1 && destroyed == 1);
  assert(selector.n_font == 0);
  free(selector.font_infos);
  FT_Done_FreeType(freetype);
  ass_library_done(library);
  puts("Real libass embedded fonts: failed provider add destroys font data once");
}
