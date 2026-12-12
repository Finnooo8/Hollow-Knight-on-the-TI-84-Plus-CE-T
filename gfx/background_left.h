#ifndef BGLEFT_appvar_include_file
#define BGLEFT_appvar_include_file

#ifdef __cplusplus
extern "C" {
#endif

#define BGLEFT_appvar_size 38402
#define back_ground_left_gfx_palette_offset 96
#define background_left_width 160
#define background_left_height 240
#define BGLEFT_back_ground_left_gfx_background_left_index 0
#define background_left ((gfx_sprite_t*)BGLEFT_appvar[0])
#define BGLEFT_entries_num 1
extern unsigned char *BGLEFT_appvar[1];
unsigned char BGLEFT_init(void);

#ifdef __cplusplus
}
#endif

#endif
