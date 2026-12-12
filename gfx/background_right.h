#ifndef BGRIGHT_appvar_include_file
#define BGRIGHT_appvar_include_file

#ifdef __cplusplus
extern "C" {
#endif

#define BGRIGHT_appvar_size 38402
#define back_ground_right_gfx_palette_offset 96
#define background_right_width 160
#define background_right_height 240
#define BGRIGHT_back_ground_right_gfx_background_right_index 0
#define background_right ((gfx_sprite_t*)BGRIGHT_appvar[0])
#define BGRIGHT_entries_num 1
extern unsigned char *BGRIGHT_appvar[1];
unsigned char BGRIGHT_init(void);

#ifdef __cplusplus
}
#endif

#endif
