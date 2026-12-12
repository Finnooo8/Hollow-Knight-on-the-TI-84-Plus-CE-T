#ifndef HSLEFT_appvar_include_file
#define HSLEFT_appvar_include_file

#ifdef __cplusplus
extern "C" {
#endif

#define HSLEFT_appvar_size 38402
#define hs_left_gfx_palette_offset 192
#define hs_left_width 160
#define hs_left_height 240
#define HSLEFT_hs_left_gfx_hs_left_index 0
#define hs_left ((gfx_sprite_t*)HSLEFT_appvar[0])
#define HSLEFT_entries_num 1
extern unsigned char *HSLEFT_appvar[1];
unsigned char HSLEFT_init(void);

#ifdef __cplusplus
}
#endif

#endif
