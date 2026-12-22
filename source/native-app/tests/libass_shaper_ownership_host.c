// Exercise the real upstream helper with HarfBuzz's allocation-failure contract.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <hb.h>
#include <ft2build.h>
#include FT_FREETYPE_H

static unsigned destroyed;
static hb_blob_t *failed_blob(const char *data, unsigned length,
                             hb_memory_mode_t mode, void *user_data,
                             hb_destroy_func_t destroy) {
  (void)data;
  (void)length;
  (void)mode;
  ++destroyed;
  destroy(user_data);
  return hb_blob_get_empty();
}

#define hb_blob_create failed_blob
#include "ass_shaper.c"
#undef hb_blob_create

int main(int argc, char **argv) {
  assert(argc == 2);
  FT_Library library;
  FT_Face face;
  assert(!FT_Init_FreeType(&library));
  assert(!FT_New_Face(library, argv[1], 0, &face));
  hb_blob_t *blob = get_reference_table(NULL, HB_TAG('c', 'm', 'a', 'p'), face);
  assert(blob == hb_blob_get_empty() && destroyed == 1);
  hb_blob_destroy(blob);
  FT_Done_Face(face);
  FT_Done_FreeType(library);
  puts("Real libass shaper: failed blob creation releases table storage once");
}
