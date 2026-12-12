#ifndef HSRIGHT_appvar_include_file
#define HSRIGHT_appvar_include_file

#ifdef __cplusplus
extern "C" {
#endif

#define HSRIGHT_appvar_size 38402
#define hs_right_gfx_palette_offset 192
#define hs_right_width 160
#define hs_right_height 240
#define HSRIGHT_hs_right_gfx_hs_right_index 0
#define hs_right ((gfx_sprite_t*)HSRIGHT_appvar[0])
#define HSRIGHT_entries_num 1
extern unsigned char *HSRIGHT_appvar[1];
unsigned char HSRIGHT_init(void);

#ifdef __cplusplus
}
#endif

#endif
