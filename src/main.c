#include <graphx.h>
#include <keypadc.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <sys/timers.h>

#include "gfx.h"
#include "gfx/background_left.h"
#include "gfx/background_right.h"
#include "gfx/hs_left.h"
#include "gfx/hs_right.h"
#include "save.h"

#define BIT_SHIFT 8

// Mirror.
uint8_t sprite_buffer[2 + 83 * 88];
static void mirror_sprite_to_gfx(uint8_t *src, uint8_t *dst_buf, int w, int h){
    dst_buf[0] = (uint8_t)w;
    dst_buf[1] = (uint8_t)h;
    uint8_t *dst_pixels = dst_buf + 2;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            dst_pixels[y * w + (w - 1 - x)] = src[y * w + x];
}
// Player setup.
#define PALETTE_DROWN_FRAMES 7
#define IDLE_KNIGHT_W 12
#define IDLE_KNIGHT_H 29
#define WALK_KNIGHT_W 13
#define WALK_KNIGHT_H 28
#define JUMP_KNIGHT_W 16
#define JUMP_KNIGHT_H 28
#define ATTACK_W 24
#define ATTACK_H 20
#define ATTACK_UPDOWN_W 24
#define ATTACK_UPDOWN_H 20
#define ATTACK_FRAMES 3
#define ATTACK_TIME 2
#define PLAYER_MOVE_FRAMES 4
#define P_ATTACK_COOLDOWN 9
#define SPIRIT_W 38
#define SPIRIT_H 20
#define MASK_ANIM_SPEED 5
#define MASK_FRAMES 3
#define P_INVIC_FRAMES 33

#define GROUND_Y (184 << BIT_SHIFT)
#define BORDER_LEFT (35 << BIT_SHIFT)
#define BORDER_RIGHT (274 << BIT_SHIFT)
#define GRAVITY 210
#define PLAYER_SPEED 640
#define PLAYER_JUMP_FORCE -2560
#define PLAYER_POGO_FORCE -1600
#define KNOCKBACK 1280

#define HEAL_DURATION 45
#define HEAL_AMOUNT 1
#define HEAL_SOUL_COST 33

typedef enum {
    IDLE,
    WALK,
    JUMP
} PlayerState;
typedef struct {
    int x, y;
    int vel_x, vel_y;
    bool on_ground;
    bool facing_right;
    bool facing_left;
    bool facing_up;
    bool facing_down;
    bool faced_right;
    PlayerState state;
    uint8_t anim_frame;
    uint8_t attack_frame;
    bool is_attacking;
    uint8_t attack_cooldown;
    bool is_spelling;
    uint8_t soul;
    uint8_t healt;
    bool mask_anim_active;
    uint8_t mask_anim_frame;
    uint8_t mask_anim_timer;
    bool invic;
    uint8_t invic_timer;
    uint8_t spirit_frames;
    uint8_t spirit_timer;
    bool heal_1;
    bool heal_2;
    bool heal_3;
    bool is_healing;
    uint8_t heal_timer;
    bool pogoed;
} Player;
Player player = {
    .x = 250 << BIT_SHIFT,// Normal start at 250.
    .y = GROUND_Y,
    .on_ground = true,
    .facing_right = false,
    .facing_left = true,
    .facing_up = false,
    .facing_down = false,
    .faced_right = false,
    .state = IDLE,
    .anim_frame = 0,
    .attack_frame = 0,
    .is_attacking = false,
    .attack_cooldown = 0,
    .is_spelling = false,
    .soul = 0,
    .healt = 5,
    .mask_anim_active = false,
    .mask_anim_frame = 0,
    .mask_anim_timer = 0,
    .invic = false,
    .invic_timer = 0,
    .spirit_frames = 0,
    .spirit_timer = 0,
    .heal_1 = false,
    .heal_2 = false,
    .heal_3 = false,
    .is_healing = false,
    .heal_timer = 0,
    .pogoed = false
};

typedef struct {
    int x , y;
    bool spell_faced_right;
    bool hit;
} Spell;
#define SPIRIT_SPEED 2560
#define MAX_SPIRITS 5
Spell spirit[MAX_SPIRITS];
int spirit_count = 0;

#define KNIGHT_PAL_START 223
#define KNIGHT_PAL_COUNT 15
static uint16_t black_pal[KNIGHT_PAL_COUNT];
static uint8_t knight_flash = 0;
// Hornet:).
#define H_IDLE_W 32
#define H_IDLE_H 32
#define H_JUMP_W 32
#define H_JUMP_H 30
#define H_RUN_W 32
#define H_RUN_H 31
#define H_THROW_W 40
#define H_THROW_H 33
#define H_PROJECTILE_W 45
#define H_PROJECTILE_H 5
#define H_DASH_W 40
#define H_DASH_H 23

#define H_TS_W 24
#define H_TS_H 28
#define H_AIR_LUNGE_W 26
#define H_AIR_LUNGE_H 28

#define H_IDLE_FRAMES 2
#define H_JUMP_FRAMES 3
#define H_RUN_FRAMES 4
#define H_THROW_FRAMES 5
#define H_PROJECTILE_FRAMES 2
#define H_DASH_FRAMES 1

bool disable_gravity = false;

typedef enum {
    H_IDLE,
    H_RUN,
    H_DASH,
    H_THROW,
    H_JUMP,
    H_TS,
    H_AIR_LUNGE
} H_State;
typedef enum {
    DASH,
    THROW,
    REGULAR_JUMP,
    THREAD_STORM,
    AIR_LUNGE,
    SLEEP
} H_ATTACK;
typedef struct {
    int x, y;
    int vel_x, vel_y;
    H_State state;
    bool facing_right;
    uint8_t anim_frame;
    uint8_t anim_timer;
    int healt;
    bool staggerd;
    H_ATTACK attack;
    bool attack_done;
    int target_x;
    bool on_ground;
    uint8_t frames;
    bool lives;
    uint8_t first_frames;
    uint8_t throw_frame;
    uint8_t TS_frame;
    uint8_t sleep_timer;
    H_ATTACK last_attack;
} Enemy;
Enemy hornet = {
    .x = 100 << BIT_SHIFT,// Normal start = 100. Player is at 250
    .y = GROUND_Y,
    .state = H_IDLE,
    .facing_right = true,// Normal = true.
    .anim_frame = 0,
    .anim_timer = 0,
    .healt = 225,
    .staggerd = false,
    .attack = AIR_LUNGE,
    .attack_done = false,
    .on_ground = true,
    .lives = true,
    .first_frames = 45,
    .throw_frame = 0,
    .TS_frame = 0,
    .sleep_timer = 0,
    .last_attack = AIR_LUNGE
};
void Hornet_New_Attack(){
    hornet.vel_x = 0;
    hornet.vel_y = 0;
    hornet.state = H_IDLE;
    disable_gravity = false;
    bool reroll = true;
    if(hornet.x > player.x){hornet.facing_right = false;}
    else{hornet.facing_right = true;}
    if(hornet.attack == SLEEP){
        while(reroll == true){
            int random_number = (rand() % 5);
            switch(random_number){
                case 0:
                    hornet.attack = DASH; break;
                case 1:
                    hornet.attack = THROW; break;
                case 2:
                    hornet.attack = REGULAR_JUMP; break;
                case 3:
                    hornet.attack = THREAD_STORM; break;
                case 4:
                    hornet.attack = AIR_LUNGE; break;
                default:
                    break;
            }
            if(hornet.attack != hornet.last_attack){reroll = false;}
        }
    }
    else{
        hornet.attack = SLEEP;
    }
}
#define H_RUN_SPEED 640

#define H_DASH_SPEED 1440
bool dash_check1 = false;
bool dash_check2 = false;

#define PROJECTILE_SPEED 1800
#define WAIT_FRAMES 10
bool throw_check1 = false;
bool throw_check2 = false;
bool throw_check3 = false;
bool throw_check4 = false;
bool throw_check5 = false;
bool throw_check6 = false;
bool throw_check7 = false;
bool projectile_check = false;
bool projectile_check2 = false;
uint8_t throw_timer = 0;
uint8_t projectile_timer = 0;

typedef struct {
    int x, y;
    bool facing_right;
    bool is_active;
    int vel_x;
    int target_x;
    uint8_t wait_frames;
    uint8_t frame;
} Projectile;
Projectile projectile = {
    .is_active = false,
    .wait_frames = WAIT_FRAMES,
    .frame = 0
};

#define AIR_SIDE_FORCE 1240
#define AIR_SIDE_FORCE2 1500
bool jump_check1 = false;
bool jump_check2 = false;
int jump_force;
int air_side_force;
int dx;
int dy;

#define TS_TIME 50
int TS_frames_n;
bool TS_check1 = false;
bool TS_check2 = false;
bool TS_check3 = false;
bool TS_check4 = false;
bool TS_check5 = false;
bool TS_check6 = false;

#define AIR_LUNGE_JUMP_FORCE -4205
#define AIR_LUNGE_SPEED 1600
bool air_check1 = false;
bool air_check2 = false;
bool air_check3 = false;
bool air_check4 = false;
bool air_check5 = false;
bool air_check6 = false;

// Setup for homescreen but hornet also needs them.
bool ascended_menu = false;
bool radiant_menu = false;
bool thanks_menu = false;
bool doing_ascended = false;
bool doing_attuned = false;
bool doing_radiant = false;
bool home_screen = true;
#define SLEEP_TIME 14
void Hornet_AI(){
    // to run main = C:\CEdev-Windows\CEdev\bin\make.exe
    int px = player.x >> BIT_SHIFT;
    int py = player.y >> BIT_SHIFT;
    int hx = hornet.x >> BIT_SHIFT;
    int hy = hornet.y >> BIT_SHIFT;
    
    if(hornet.healt < 0){
        if(doing_attuned == true){ascended_menu = true;}
        else if(doing_ascended == true){radiant_menu = true;}
        else if(doing_radiant == true){thanks_menu = true;}
        Save_Game();
        hornet.lives = false;
        home_screen = true;
    }

    if(hornet.staggerd == false){
        switch(hornet.attack){
            case DASH: // Works i think.
                hornet.state = H_DASH;
                if(dash_check1 == false){
                    if(hx > px){hornet.facing_right = false;}
                    if(hx < px){hornet.facing_right = true;}
                    if(hornet.facing_right == true){
                        if((px - hx) <= 120){hornet.target_x = px;}
                        else{hornet.target_x = hx + 120;}
                        if(hornet.target_x >= (BORDER_RIGHT >> BIT_SHIFT)){hornet.target_x = (BORDER_RIGHT >> BIT_SHIFT) - 4;}
                    }
                    else{
                        if((hx - px) <= 120){hornet.target_x = px;}
                        else{hornet.target_x = hx - 120;}
                        if(hornet.target_x <= (BORDER_LEFT >> BIT_SHIFT)){hornet.target_x = (BORDER_LEFT >> BIT_SHIFT) + 4;}
                    }
                    if(hornet.on_ground == true){
                        if(hornet.facing_right == true){hornet.vel_x = H_DASH_SPEED;}
                        else{hornet.vel_x = -H_DASH_SPEED;}
                        dash_check1 = true;
                    }
                }
                else if(dash_check1 == true){
                    if(hornet.facing_right == true){if(hx > hornet.target_x){dash_check2 = true;}}
                    else{if(hx < hornet.target_x){dash_check2 = true;}}
                }
                if(dash_check2 == true){
                    dash_check1 = false;
                    dash_check2 = false;
                    hornet.last_attack = DASH;
                    Hornet_New_Attack();  
                }
                break;
            case THROW: // Works i think, Pogo and Damage from projectile in a other function.
                if((throw_check1 == false) && (throw_check2 == false)){// set a target, move to target and flip, make her ready for throw. WORKS!
                    hornet.state = H_RUN;
                    if(hx > 120){
                        hornet.facing_right = true;
                        hornet.vel_x = H_RUN_SPEED;
                        hornet.target_x = (BORDER_RIGHT >> BIT_SHIFT) - 20;
                        if(hx >= hornet.target_x){
                            throw_check1 = true;
                            hornet.vel_x = 0;
                            hornet.facing_right = false;
                        }
                    }
                    else{
                        hornet.facing_right = false;
                        hornet.vel_x = -H_RUN_SPEED;
                        hornet.target_x = (BORDER_LEFT >> BIT_SHIFT) + 5;
                        if(hx < hornet.target_x){
                            throw_check1 = true;
                            hornet.vel_x = 0;
                            hornet.facing_right = true;
                        }
                    }
                }
                else if((throw_check1 == true) && (hornet.throw_frame != 4) && (throw_check2 == false)){
                    hornet.state = H_THROW;
                    if(throw_timer >= 10){
                        hornet.throw_frame += 1;
                        throw_timer = 0;
                    }
                }
                else{
                    throw_check2 = true;
                    throw_check6 = true;
                }

                if((throw_check2 == true) && (throw_check3 == false)){// Spawn Projectile.
                    hornet.state = H_THROW;
                    if(hornet.facing_right == true){
                        projectile.vel_x = PROJECTILE_SPEED;
                        projectile.target_x = (BORDER_RIGHT >> BIT_SHIFT) - (H_PROJECTILE_W + 20);
                        projectile.facing_right = true;
                    }
                    else{
                        projectile.vel_x = -PROJECTILE_SPEED;
                        projectile.target_x = (BORDER_LEFT >> BIT_SHIFT) + H_PROJECTILE_W;
                        projectile.facing_right = false;
                    }
                    projectile.x = hornet.x;
                    projectile.y = hornet.y + (10 << BIT_SHIFT);
                    projectile.is_active = true;
                    throw_check3 = true;
                }
                if((throw_check3 == true) && (throw_check4 == false)){// Move projectile.
                    projectile_check2 = true;
                    hornet.state = H_THROW;

                    int distance_left;
                    if(hornet.facing_right == true){distance_left = projectile.target_x - (projectile.x >> BIT_SHIFT);}
                    else {distance_left = (projectile.x >> BIT_SHIFT) - projectile.target_x;}
                    int spd = distance_left * 24;
                    if(spd <= 256){projectile.frame = 1;}
                    if(spd > PROJECTILE_SPEED){spd = PROJECTILE_SPEED;}
                    if(spd <= 128){spd = 0; throw_check4 = true;}
                    if(hornet.facing_right == true){projectile.vel_x = spd;}
                    else{projectile.vel_x = -spd;}
                    projectile.x += projectile.vel_x;
                }


                if((throw_check4 == true) && (throw_check5 == false)){// Check if projectile returned.
                    if(throw_check7 == true){
                        if(abs(projectile.vel_x) < PROJECTILE_SPEED){
                            if(projectile.facing_right == true){projectile.vel_x += -48;}
                            else{projectile.vel_x += 48;}
                        }
                        projectile.x += projectile.vel_x;
                    }
                    else{
                        if(projectile.wait_frames <= 0){throw_check7 = true;}
                        projectile.wait_frames -= 1;
                    }
                    
                    hornet.state = H_THROW;
                    if(projectile.facing_right == true){
                        if(projectile.x < hornet.x){
                            projectile.is_active = false;
                            throw_check5 = true;
                        }
                    }
                    else{
                        if(projectile.x > hornet.x){
                            projectile.is_active = false;
                            throw_check5 = true;
                        }
                    }
                    
                }
                if(projectile_check2 == true){projectile_timer += 1;}
                if(projectile_timer >= 20){
                        if(projectile_check == false){projectile.y = hornet.y + (9 << BIT_SHIFT); projectile_check = true;}
                        else{projectile.y = hornet.y + (10 << BIT_SHIFT); projectile_check = false;} 
                        projectile_timer = 0; 
                }
                if(((hornet.throw_frame == 4) || (hornet.throw_frame == 5)) && (throw_check6 == true)){
                    if(throw_timer >= 10){
                            if(hornet.throw_frame == 4){hornet.throw_frame += 1;}
                            else{hornet.throw_frame -= 1;}
                            throw_timer = 0;
                    }
                }
                throw_timer += 1;
                if(throw_check5 == true){// Reset.
                    throw_check1 = false;
                    throw_check2 = false;
                    throw_check3 = false;
                    throw_check4 = false;
                    throw_check5 = false;
                    throw_check6 = false;
                    throw_check7 = false;
                    projectile_check = false;
                    projectile_check2 = false;
                    projectile_timer = 0;
                    projectile.wait_frames = WAIT_FRAMES;
                    hornet.throw_frame = 0;
                    projectile.frame = 0;
                    hornet.last_attack = THROW;
                    Hornet_New_Attack();
                }
                break;
            case REGULAR_JUMP: // Works but less tested.
                if(jump_check1 == false){// Set target.
                    hornet.state = H_JUMP;
                    hornet.target_x = px;
                    if(hornet.facing_right == true){dx = px - hx;}
                    else{dx = hx - px;}

                    int T = (dx * 256) / AIR_SIDE_FORCE;

                    jump_force = -(T * 97);                 

                    hornet.vel_y = jump_force;
                    if(hornet.facing_right == true){
                        hornet.vel_x = AIR_SIDE_FORCE;
                    }
                    else{hornet.vel_x = -AIR_SIDE_FORCE;}
                    
                    hornet.on_ground = false;
                    jump_check1 = true;
                }
                if((jump_check1 == true) && (jump_check2 == false)){// Stop at target.
                    if(hornet.facing_right == true){
                        if(hx >= hornet.target_x){
                            hornet.vel_x = 0;
                            jump_check2 = true;
                        }
                    }
                    else{
                        if(hx <= hornet.target_x){
                            hornet.vel_x = 0;
                            jump_check2 = true;
                        }
                    }
                }

                if((jump_check2 == true) && (jump_check1 == true)){
                    hornet.on_ground = true;
                    jump_check1 = false;
                    jump_check2 = false;
                    hornet.last_attack = REGULAR_JUMP;
                    Hornet_New_Attack();
                }
                break;
            
            case THREAD_STORM: // TS PMO but works i geuss.
                if((TS_check1 == false) && (TS_check2 == false) && (TS_check3 == false)){// Set target choose run or jump.
                    if(hornet.facing_right == true){
                        dx = px - hx;
                    }
                    else{dx = hx- px;}
                    hornet.target_x = px;
                    if(dx <= 100){
                        TS_check2 = true;
                    }
                    else{TS_check3 = true;}
                    TS_check1 = true;
                }
                if(TS_check2 == true){// Run.
                    hornet.state = H_RUN;
                    if(hornet.facing_right == true){
                        hornet.vel_x = H_RUN_SPEED;
                        if(hx >= hornet.target_x){
                            hornet.vel_x = 0;
                            TS_check4 = true;
                            TS_check2 = false;
                            
                        }
                    }
                    else{
                        hornet.vel_x = -H_RUN_SPEED;
                        if(hx <= hornet.target_x){
                            hornet.vel_x = 0;
                            TS_check4 = true; 
                            TS_check2 = false;
                        }
                    }
                }
                if(TS_check3 == true){// Jump.
                    hornet.state = H_JUMP;
                    if(hornet.facing_right == true){dx = px - hx;}
                    else{dx = hx - px;}

                    int T = (dx * 256) / AIR_SIDE_FORCE;
                     
                    if(hornet.facing_right == true){
                        if(dx >= 170){
                            jump_force = -(T * 97) + 100;  
                            hornet.vel_x = AIR_SIDE_FORCE2;
                        }
                        else{
                            jump_force = -(T * 97) - 750;  
                            hornet.vel_x = AIR_SIDE_FORCE;
                        }
                    }
                    else{
                        if(dx >= 170){
                            jump_force = -(T * 97) + 100;  
                            hornet.vel_x = -AIR_SIDE_FORCE2;
                        }
                        else{
                            jump_force = -(T * 97) - 750;  
                            hornet.vel_x = -AIR_SIDE_FORCE;
                        }
                    }
                    hornet.vel_y = jump_force;
                    
                    hornet.on_ground = false;
                    TS_check3 = false;
                    TS_check6 = true;
                }
                if(TS_check6 == true){// Check jump pos.
                    if(hornet.facing_right == true){
                        if(hx >= hornet.target_x){
                            hornet.vel_x = 0;
                            hornet.vel_y = 0;
                            disable_gravity = true;
                            TS_check4 = true;
                            TS_check6 = false;
                        }
                    }
                    else{
                        if(hx <= hornet.target_x){
                            hornet.vel_x = 0;
                            hornet.vel_y = 0;
                            disable_gravity = true;
                            TS_check4 = true;
                            TS_check6 = false;
                        }
                    }
                }

                if(TS_check4 == true){// Hornet TS start.
                    hornet.state = H_TS;
                    hornet.TS_frame = 7;
                    if(TS_frames_n >= 10){
                        TS_frames_n = 0;
                        TS_check4 = false;
                        TS_check5 = true;
                        hornet.anim_timer = 0;
                        hornet.TS_frame = 0;
                    }
                    else{TS_frames_n += 1;}
                }
                if(TS_check5 == true){// Hornet TS
                    hornet.state = H_TS;
                    if(hornet.anim_timer >= 2){
                        hornet.TS_frame += 1;
                        hornet.anim_timer = 0;
                        if(hornet.TS_frame == 7){
                            hornet.TS_frame = 0;                     
                        }
                    }
                    else{hornet.anim_timer += 1; TS_frames_n += 1;}
                    if(TS_frames_n >= TS_TIME){
                        disable_gravity = false;
                        TS_check1 = false;
                        TS_check2 = false;
                        TS_check3 = false;
                        TS_check4 = false;
                        TS_check5 = false;
                        TS_check6 = false;
                        hornet.TS_frame = 0;
                        hornet.anim_timer = 0;
                        TS_frames_n = 0;
                        hornet.state = H_IDLE;
                        hornet.last_attack = THREAD_STORM;
                        Hornet_New_Attack();
                        break;
                    }
                }
                break;
            case AIR_LUNGE: // Works probaly.
                if(air_check1 == false){// Set target.
                    hornet.target_x = px;
                    if(hornet.facing_right == true){
                        dx = px - hx;
                    }
                    else{
                        dx = hx - px;
                    }
                    if(dx >= 150){// Jump.
                        air_check2 = true;
                        air_check1 = true;
                    }
                    else{// Go to a jump_pos.
                        air_check1 = true; 
                        if(hornet.facing_right == true){hornet.target_x = hx - (150 - dx);}
                        else{hornet.target_x = hx + (150 - dx);}
                        if(dx > 70){
                            if(hornet.target_x > BORDER_RIGHT >> BIT_SHIFT){hornet.target_x = BORDER_RIGHT >> BIT_SHIFT;}
                            else if(hornet.target_x < BORDER_LEFT >> BIT_SHIFT){hornet.target_x = BORDER_LEFT >> BIT_SHIFT;}
                        }
                        else{air_check5 = true;}
                    } 
                }
                if((air_check1 == true) && (air_check2 == false) && (air_check6 == false)){// Move to target.
                    hornet.state = H_RUN;
                    if(hornet.target_x >= hx){
                        hornet.facing_right = true;
                        hornet.vel_x = H_RUN_SPEED;
                    }
                    else{
                        hornet.facing_right = false;
                        hornet.vel_x = -H_RUN_SPEED;
                    }
                    air_check6 = true;
                }
                if(air_check6 == true){
                    if(hornet.facing_right == true){
                        if(hx >= hornet.target_x){
                            hornet.facing_right = false;
                            hornet.vel_x = 0;
                            air_check2 = true;
                            air_check6 = false;
                        }
                    }
                    else if(hx <= hornet.target_x){
                        hornet.facing_right = true;
                        hornet.vel_x = 0;
                        air_check2 = true;
                        air_check6 = false;
                    }
                }
                if((air_check2 == true) && (air_check3 == false)){// Jump.
                    hornet.state = H_JUMP;
                    jump_force = AIR_LUNGE_JUMP_FORCE / 210 * dx;
                    hornet.vel_y = jump_force;
                    if(hornet.facing_right == true){
                        hornet.vel_x = AIR_SIDE_FORCE;
                        hornet.target_x = hx + (dx / 2);
                    }
                    else{
                        hornet.vel_x = -AIR_SIDE_FORCE;
                        hornet.target_x = hx - (dx / 2);
                    }
                    air_check3 = true;
                }
                if((air_check3 == true) && (air_check4 == false)){// Check if at jump_pos_air.
                    if(hornet.facing_right){
                        if(hx >= hornet.target_x){
                            air_check4 = true;
                            disable_gravity = true;
                            hornet.target_x = hx + (dx / 2);
                        }
                    }
                    else{
                        if(hx <= hornet.target_x){
                            air_check4 = true;
                            disable_gravity = true;
                            hornet.target_x = hx - (dx / 2);
                        }
                    }
                }
                if(air_check4 == true){// LUNGE!
                    hornet.state = H_AIR_LUNGE;
                    hornet.vel_y = AIR_LUNGE_SPEED;

                    if(hornet.facing_right == true){
                        if(hx <= hornet.target_x){
                            hornet.vel_x = AIR_LUNGE_SPEED;
                        }
                        else{air_check5 = true;}
                    }
                    else{
                        if(hx >= hornet.target_x){
                            hornet.vel_x = -AIR_LUNGE_SPEED;
                        }
                        else{air_check5 = true;}
                    }
                    

                }
                if(air_check5 == true){
                    hornet.state = H_IDLE;
                    hornet.vel_x = 0;
                    hornet.vel_y = 0;
                    air_check1 = false;
                    air_check2 = false;
                    air_check3 = false;
                    air_check4 = false;
                    air_check5 = false;
                    air_check6 = false;
                    disable_gravity = false;
                    hornet.last_attack = AIR_LUNGE;
                    Hornet_New_Attack();
                }
                break;
            case SLEEP:
                hornet.state = H_IDLE;
                if(hornet.sleep_timer < SLEEP_TIME){
                    hornet.sleep_timer += 1;
                }
                else{
                    hornet.sleep_timer = 0;
                    Hornet_New_Attack();
                }
                break;
            default:
                Hornet_New_Attack();
                break;
        }
    }

    // Bounds and others.
    if(disable_gravity == true){
        if(hornet.attack == THREAD_STORM){
            hornet.vel_y = 0;
            hornet.vel_x = 0;
        }
    }
    else{hornet.vel_y += GRAVITY;}
    hornet.x += hornet.vel_x;
    hornet.y += hornet.vel_y;

    if(hornet.y > GROUND_Y){
        hornet.y = GROUND_Y;
        hornet.vel_y = 0;
        hornet.on_ground = true;
    }
    if(hornet.x < BORDER_LEFT){hornet.x = BORDER_LEFT;}
    if(hornet.x > BORDER_RIGHT){hornet.x = BORDER_RIGHT;}

}
#define HORNET_PAL_START 238
#define HORNET_PAL_COUNT 15
static uint16_t white_pal[HORNET_PAL_COUNT];
static uint8_t hornet_flash = 0;
// Colliding/hitboxes.
#define FAIR_BOX 10
bool Player_Hornet_Colliding(){
    if(hornet.lives == false){return false;}
    uint8_t player_w;
    uint8_t player_h;
    switch(player.state){
        case IDLE: player_w = IDLE_KNIGHT_W - FAIR_BOX; player_h = IDLE_KNIGHT_H - FAIR_BOX; break;
        case WALK: player_w = WALK_KNIGHT_W - FAIR_BOX; player_h = WALK_KNIGHT_H - FAIR_BOX; break;
        case JUMP: player_w = JUMP_KNIGHT_W - FAIR_BOX; player_h = JUMP_KNIGHT_H - FAIR_BOX; break;
        default: player_w = IDLE_KNIGHT_W - FAIR_BOX; player_h = IDLE_KNIGHT_H - FAIR_BOX; break;
    }
    uint8_t hornet_w;
    uint8_t hornet_h;
    switch(hornet.state){
        case H_IDLE: hornet_w = H_IDLE_W - FAIR_BOX; hornet_h = H_IDLE_H - FAIR_BOX; break;
        case H_RUN: hornet_w = H_RUN_W - FAIR_BOX; hornet_h = H_RUN_H - FAIR_BOX; break;
        case H_DASH: hornet_w = H_DASH_W - FAIR_BOX; hornet_h = H_DASH_H - FAIR_BOX; break;
        case H_THROW: hornet_w = H_THROW_W - FAIR_BOX; hornet_h = H_THROW_H - FAIR_BOX; break;
        case H_JUMP: hornet_w = H_JUMP_W - FAIR_BOX; hornet_h = H_JUMP_H - FAIR_BOX; break;
        case H_TS: 
            if(hornet.TS_frame != 0){hornet_w = 90; hornet_h = 80; break;}
            else{hornet_w = H_IDLE_W - FAIR_BOX; hornet_h = H_IDLE_H - FAIR_BOX; break;}
        case H_AIR_LUNGE: hornet_w = H_AIR_LUNGE_W; hornet_h = H_AIR_LUNGE_H; break;
        default: hornet_w = H_IDLE_W - FAIR_BOX; hornet_h = H_IDLE_H - FAIR_BOX; break;
    }
    int px = player.x >> BIT_SHIFT;
    int py = player.y >> BIT_SHIFT;
    int hx = hornet.x >> BIT_SHIFT;
    int hy = hornet.y >> BIT_SHIFT;

    // Hornet.
    if(hornet.state == H_TS){
        int ts_w = 90;
        int ts_h = 70;

        int ts_x = hx - (ts_w / 2);
        int ts_y = hy - 10;

        if(px < ts_x + ts_w &&
            px + player_w > ts_x &&
            py < ts_y + ts_h &&
            py + player_h > ts_y){
            return true;
        }
    }
    else{
        if(px < hx + hornet_w && px + player_w > hx && py < hy + hornet_h && py + player_h > hy){
            return true;
        }
    }

    // Projectile.
    if(projectile.is_active == true){
        int prx = projectile.x >> BIT_SHIFT;
        int pry = projectile.y >> BIT_SHIFT;
        if(px < prx + H_PROJECTILE_W && px + player_w > prx && py < pry + H_PROJECTILE_H && py + player_h > pry){
            return true;
        }
    }
    return false;
}
bool Player_Attacking_Hornet(){
    if(!player.is_attacking){return false;}
    uint8_t hornet_w;
    uint8_t hornet_h;
    switch(hornet.state){
        case H_IDLE: hornet_w = H_IDLE_W - FAIR_BOX; hornet_h = H_IDLE_H - FAIR_BOX; break;
        case H_RUN: hornet_w = H_RUN_W - FAIR_BOX; hornet_h = H_RUN_H - FAIR_BOX; break;
        case H_DASH: hornet_w = H_DASH_W - FAIR_BOX; hornet_h = H_DASH_H - FAIR_BOX; break;
        case H_THROW: hornet_w = H_THROW_W - FAIR_BOX; hornet_h = H_THROW_H - FAIR_BOX; break;
        case H_JUMP: hornet_w = H_JUMP_W - FAIR_BOX; hornet_h = H_JUMP_H - FAIR_BOX; break;
        default: hornet_w = H_IDLE_W - FAIR_BOX; hornet_h = H_IDLE_H - FAIR_BOX; break;
    }
    uint8_t attack_w = 0;
    uint8_t attack_h = 0;
    int attack_x = 0;
    int attack_y = 0;
    // Player and Hornet positions in whole pixels.
    int px = player.x >> BIT_SHIFT;
    int py = player.y >> BIT_SHIFT;
    int hx = hornet.x >> BIT_SHIFT;
    int hy = hornet.y >> BIT_SHIFT;
    // Same offsets as where the slash sprite is drawn.
    if(player.facing_right == true){
        attack_w = ATTACK_W + FAIR_BOX; attack_h = ATTACK_H;
        attack_x = px + 16; attack_y = py;
    }
    else if(player.facing_left == true){
        attack_w = ATTACK_W + FAIR_BOX; attack_h = ATTACK_H;
        attack_x = px - 16; attack_y = py;
    }
    else if(player.facing_up == true){
        attack_w = ATTACK_UPDOWN_W; attack_h = ATTACK_UPDOWN_H + FAIR_BOX;
        attack_x = px; attack_y = py - ATTACK_UPDOWN_H;
    }
    else if(player.facing_down == true){
        attack_w = ATTACK_UPDOWN_W; attack_h = ATTACK_UPDOWN_H + FAIR_BOX;
        attack_x = px; attack_y = py + 54 - ATTACK_UPDOWN_H - 15;
    }
    return (attack_x < hx + hornet_w && attack_x + attack_w > hx && attack_y < hy + hornet_h && attack_y + attack_h > hy);
}
bool Player_Spelling_Hornet(){
    uint8_t hornet_w;
    uint8_t hornet_h;
    switch(hornet.state){
        case H_IDLE: hornet_w = H_IDLE_W - FAIR_BOX; hornet_h = H_IDLE_H - FAIR_BOX; break;
        case H_RUN: hornet_w = H_RUN_W - FAIR_BOX; hornet_h = H_RUN_H - FAIR_BOX; break;
        case H_DASH: hornet_w = H_DASH_W - FAIR_BOX; hornet_h = H_DASH_H - FAIR_BOX; break;
        case H_THROW: hornet_w = H_THROW_W - FAIR_BOX; hornet_h = H_THROW_H - FAIR_BOX; break;
        case H_JUMP: hornet_w = H_JUMP_W - FAIR_BOX; hornet_h = H_JUMP_H - FAIR_BOX; break;
        default: hornet_w = H_IDLE_W - FAIR_BOX; hornet_h = H_IDLE_H - FAIR_BOX; break;
    }
    int hx = (hornet.x >> BIT_SHIFT) + FAIR_BOX / 2;
    int hy = (hornet.y >> BIT_SHIFT) + FAIR_BOX / 2;

    for(int i = 0; i < spirit_count; i++){
        if(spirit[i].hit == true){continue;}

        int sx = spirit[i].x >> BIT_SHIFT;
        int sy = spirit[i].y >> BIT_SHIFT;

        if(sx < hx + hornet_w && sx + SPIRIT_W > hx && sy < hy + hornet_h && sy + SPIRIT_H > hy){
            spirit[i].hit = true;   // this spirit can't hit again
            return true;
        }
    }
    return false;
}
bool Player_Attacking_Projectile(){
    if(!player.is_attacking){return false;}
    if(!projectile.is_active){return false;}

    int px = player.x >> BIT_SHIFT;
    int py = player.y >> BIT_SHIFT;
    int prx = projectile.x >> BIT_SHIFT;
    int pry = projectile.y >> BIT_SHIFT;

    int attack_x, attack_y, attack_w, attack_h;
    if(player.facing_right == true){
        attack_w = ATTACK_W; attack_h = ATTACK_H;
        attack_x = px + 16; attack_y = py;
    }
    else if(player.facing_left == true){
        attack_w = ATTACK_W; attack_h = ATTACK_H;
        attack_x = px - 27; attack_y = py;
    }
    else if(player.facing_up == true){
        attack_w = ATTACK_UPDOWN_W; attack_h = ATTACK_UPDOWN_H;
        attack_x = px; attack_y = py - ATTACK_UPDOWN_H;
    }
    else if(player.facing_down == true){
        attack_w = ATTACK_UPDOWN_W; attack_h = ATTACK_UPDOWN_H;
        attack_x = px; attack_y = py + 54 - ATTACK_UPDOWN_H;
    }
    else{return false;}

    return (attack_x < prx + H_PROJECTILE_W && attack_x + attack_w > prx && attack_y < pry + H_PROJECTILE_H && attack_y + attack_h > pry);
}
// Hit-Particles
#define H_MAX_HIT_PARTICLES 28
#define H_NUM_HIT_PARTICLES 7
#define H_HIT_PARTICLE_LIFE 30

#define MAX_SPIRIT_PARTICLES 11
#define NUM_SPIRIT_PARTICLES 2
#define SPIRIT_PARTICLES_LIFE 25

#define MAX_PLAYER_PARTICLES 32
#define NUM_PLAYER_PARTICLES 8
#define PLAYER_PARTICLES_LIFE 7
#define MULTIPLIER 2

typedef struct {
    int x, y;
    int vx, vy;
    int life;
    bool active;
} hit_particle_t;

hit_particle_t h_hit_particles[H_MAX_HIT_PARTICLES];
hit_particle_t spirit_particles[MAX_SPIRIT_PARTICLES];
hit_particle_t player_particles[MAX_PLAYER_PARTICLES];

void H_Spawn_Hit_Particles(int x, int y){
    int base_vx = 0;
    int base_vy = 0;

    if (player.facing_up) {
        base_vy = -333;
    } else if (player.facing_down) {
        base_vy = 333;
    } else if (player.facing_right) {
        base_vx = 333;
    } else {
        base_vx = -333;
    }

    int spawned = 0;
    for(int i = 0; i < H_MAX_HIT_PARTICLES && spawned < H_NUM_HIT_PARTICLES; i++){
        if (!h_hit_particles[i].active) {
            h_hit_particles[i].x = x << BIT_SHIFT;
            h_hit_particles[i].y = y << BIT_SHIFT;

            h_hit_particles[i].vx = base_vx + ((rand() % 257) - 128);
            h_hit_particles[i].vy = base_vy + ((rand() % 257) - 128);

            h_hit_particles[i].life = H_HIT_PARTICLE_LIFE + rand() % 10;

            h_hit_particles[i].active = true;
            spawned++;
        }
    }
}
void Spirit_Particles(int x, int y){
    int base_vx = 0;
    int base_vy = 0;
    if(player.faced_right == true){
        base_vx = -256;
        base_vy = -256;
    }
    else{
        base_vx = 256;
        base_vy = 256;
    }

    int spawned = 0;
    for(int i = 0; i < MAX_SPIRIT_PARTICLES && spawned < NUM_SPIRIT_PARTICLES; i++){
        if(spirit_particles[i].active == false){
            spirit_particles[i].x = x << BIT_SHIFT;
            spirit_particles[i].y = y << BIT_SHIFT;

            spirit_particles[i].vx = base_vx;
            spirit_particles[i].vy = base_vy;
            if(i %  2 == 1){
                spirit_particles[i].vx = base_vx;
                spirit_particles[i].vy = -base_vy; 
            }

            spirit_particles[i].life = SPIRIT_PARTICLES_LIFE;

            spirit_particles[i].active = true;
            spawned++;
        }
    }


}
void Player_Particles(int x, int y){
    static const int dir_vx[NUM_PLAYER_PARTICLES] = {   0,  181,  256,  181,    0, -181, -256, -181};
    static const int dir_vy[NUM_PLAYER_PARTICLES] = {-256, -181,    0,  181,  256,  181,    0, -181};

    int spawned = 0;
    for(int i = 0; i < MAX_PLAYER_PARTICLES && spawned < NUM_PLAYER_PARTICLES; i++){
        if(player_particles[i].active == false){
            player_particles[i].x = x << BIT_SHIFT;
            player_particles[i].y = y << BIT_SHIFT;

            player_particles[i].vx = (dir_vx[spawned] * MULTIPLIER);
            player_particles[i].vy = (dir_vy[spawned] * MULTIPLIER);

            player_particles[i].life = PLAYER_PARTICLES_LIFE * MULTIPLIER;
            player_particles[i].active = true;
            spawned++;
        }
    }

}
// Extra Drawing_All setup.
uint8_t anim_timer = 0;
uint8_t attack_timer = 0;
void Drawing_All(){
    gfx_Sprite(background_right, 160, 0);
    gfx_Sprite(background_left, 0, 0);

    // Drawing hornet.
    if(hornet.lives == true){
        gfx_SetTransparentColor(238);
        int hx = hornet.x >> BIT_SHIFT;
        int hy = hornet.y >> BIT_SHIFT;

        switch(hornet.state){
            case H_IDLE:
                hornet.frames = H_IDLE_FRAMES; break;
            case H_DASH:
                hornet.frames = H_DASH_FRAMES; break;
            case H_JUMP:
                hornet.frames = H_JUMP_FRAMES; break;
            case H_THROW:// Manual.
                break;
            case H_RUN:
                hornet.frames = H_RUN_FRAMES; break;
            case H_TS: // Manual.
                break;
            case H_AIR_LUNGE: // 1 Frame.
                break;
            default:
                break;
        }
        if(hornet.facing_right == true){
            switch(hornet.state){
                case H_IDLE:
                    mirror_sprite_to_gfx((uint8_t *)hornet_idle_tiles[hornet.anim_frame] + 2, sprite_buffer, H_IDLE_W, H_IDLE_H);
                    gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, hx, hy);
                    break;
                case H_DASH:
                    mirror_sprite_to_gfx((uint8_t *)hornet_dash_tiles[hornet.anim_frame] + 2, sprite_buffer, H_DASH_W, H_DASH_H);
                    gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, hx, hy + 6);
                    break;
                case H_JUMP:
                    mirror_sprite_to_gfx((uint8_t *)hornet_jump_tiles[hornet.anim_frame] + 2, sprite_buffer, H_JUMP_W, H_JUMP_H);
                    gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, hx, hy);
                    break;
                case H_THROW:
                    mirror_sprite_to_gfx((uint8_t *)hornet_throw_tiles[hornet.throw_frame] + 2, sprite_buffer, H_THROW_W, H_THROW_H);
                    gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, hx, hy);
                    break;
                case H_RUN:
                    mirror_sprite_to_gfx((uint8_t *)hornet_run_tiles[hornet.anim_frame] + 2, sprite_buffer, H_RUN_W, H_RUN_H);
                    gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, hx, hy);
                    break;
                case H_TS:
                    mirror_sprite_to_gfx((uint8_t *)hornet_TS + 2, sprite_buffer, H_TS_W, H_TS_H);
                    gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, hx, hy + 4);
                    switch(hornet.TS_frame){
                        case 0:
                            gfx_TransparentSprite(hornet_TS0, hx - 18, hy - 31);
                            break;
                        case 1:
                            gfx_TransparentSprite(hornet_TS1, hx - 21, hy - 23);
                            break;
                        case 2:
                            gfx_TransparentSprite(hornet_TS2, hx - 22, hy - 21);
                            break;
                        case 3:
                            gfx_TransparentSprite(hornet_TS3, hx - 23, hy - 24);
                            break;
                        case 4:
                            gfx_TransparentSprite(hornet_TS4, hx - 25, hy - 25);
                            break;
                        case 5:
                            gfx_TransparentSprite(hornet_TS5, hx - 25, hy - 13);
                            break;
                        case 6:
                            gfx_TransparentSprite(hornet_TS6, hx - 24, hy - 17);
                            break;
                        case 7:
                            break;
                        default:
                            break;
                    }
                    break;
                case H_AIR_LUNGE:
                    mirror_sprite_to_gfx((uint8_t *)hornet_air_lunge + 2, sprite_buffer, H_AIR_LUNGE_W, H_AIR_LUNGE_H);
                    gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, hx, hy + 4);
                default:
                    break;
            }
        }
        else{
            switch(hornet.state){
                case H_IDLE:
                    gfx_TransparentSprite(hornet_idle_tiles[hornet.anim_frame], hx, hy);
                    break;
                case H_DASH:
                    gfx_TransparentSprite(hornet_dash_tiles[hornet.anim_frame], hx, hy + 6);
                    break;
                case H_JUMP:
                    gfx_TransparentSprite(hornet_jump_tiles[hornet.anim_frame], hx, hy);
                    break;
                case H_THROW:
                    gfx_TransparentSprite(hornet_throw_tiles[hornet.throw_frame], hx, hy);
                    break;
                case H_RUN:
                    gfx_TransparentSprite(hornet_run_tiles[hornet.anim_frame], hx, hy);
                    break;
                case H_TS:
                    gfx_TransparentSprite(hornet_TS, hx, hy + 4);
                    switch(hornet.TS_frame){
                        case 0:
                            gfx_TransparentSprite(hornet_TS0, hx - 18, hy - 31);
                            break;
                        case 1:
                            gfx_TransparentSprite(hornet_TS1, hx - 21, hy - 23);
                            break;
                        case 2:
                            gfx_TransparentSprite(hornet_TS2, hx - 22, hy - 21);
                            break;
                        case 3:
                            gfx_TransparentSprite(hornet_TS3, hx - 23, hy - 24);
                            break;
                        case 4:
                            gfx_TransparentSprite(hornet_TS4, hx - 25, hy - 25);
                            break;
                        case 5:
                            gfx_TransparentSprite(hornet_TS5, hx - 25, hy - 13);
                            break;
                        case 6:
                            gfx_TransparentSprite(hornet_TS6, hx - 24, hy - 17);
                            break;
                        case 7:
                            break;
                        default:
                            break;
                    }
                case H_AIR_LUNGE:
                    gfx_TransparentSprite(hornet_air_lunge, hx, hy);
                default:
                    break;
            }
        }

        if((hornet.state != H_THROW) && (hornet.state != H_TS)){
            if(hornet.anim_timer >= 10){
                hornet.anim_timer = 0;
                hornet.anim_frame += 1;
            }
            if(hornet.anim_frame >= hornet.frames){
                hornet.anim_frame = 0;
            }
            hornet.anim_timer += 1;
        }
        gfx_SetTransparentColor(0);
        if(projectile.is_active == true){
            if(projectile.facing_right == true){
                mirror_sprite_to_gfx((uint8_t *)hornet_projectile_tiles[projectile.frame] + 2, sprite_buffer, H_PROJECTILE_W, H_PROJECTILE_H);
                gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, projectile.x >> BIT_SHIFT, projectile.y >> BIT_SHIFT);
            }
            else{
                gfx_TransparentSprite(hornet_projectile_tiles[projectile.frame], projectile.x >> BIT_SHIFT, projectile.y >> BIT_SHIFT);
            }
        }
        gfx_SetTransparentColor(238);

    }
    // Drawing the player.
    gfx_SetTransparentColor(223);
    int px = player.x >> BIT_SHIFT;
    int py = player.y >> BIT_SHIFT;
    if(anim_timer >= 10){
        anim_timer = 0;
        player.anim_frame += 1;
    }
    if(player.anim_frame >= PLAYER_MOVE_FRAMES){
        player.anim_frame = 0;
    }
    
    if(player.facing_left == true){
        switch(player.state) {
            case IDLE:
                gfx_TransparentSprite(idle_knights_tiles[player.anim_frame], px, py);
                break;
            case WALK:
                gfx_TransparentSprite(walk_knights_tiles[player.anim_frame], px, py);
                break;
            case JUMP:
                gfx_TransparentSprite(jump_knights_tiles[player.anim_frame], px, py);
                break;
            default:
                gfx_TransparentSprite(idle_knights_tiles[player.anim_frame], px, py);
                break;
        }
    }
    else if(player.facing_right == true){
        switch(player.state) {
            case IDLE:
                mirror_sprite_to_gfx((uint8_t *)idle_knights_tiles[player.anim_frame] + 2, sprite_buffer, IDLE_KNIGHT_W, IDLE_KNIGHT_H);
                gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, px, py);
                break;
            case WALK:
                mirror_sprite_to_gfx((uint8_t *)walk_knights_tiles[player.anim_frame] + 2, sprite_buffer, WALK_KNIGHT_W, WALK_KNIGHT_H);
                gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, px, py);
                break;
            case JUMP:
                mirror_sprite_to_gfx((uint8_t *)jump_knights_tiles[player.anim_frame] + 2, sprite_buffer, JUMP_KNIGHT_W, JUMP_KNIGHT_H);
                gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, px, py);
                break;
            default:
                mirror_sprite_to_gfx((uint8_t *)idle_knights_tiles[player.anim_frame] + 2, sprite_buffer, IDLE_KNIGHT_W, IDLE_KNIGHT_H);
                gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, px, py);
                break;
        }
    }
    else if(player.faced_right == true){
        if(player.facing_up == true){
            mirror_sprite_to_gfx((uint8_t *)up_knight + 2, sprite_buffer, 13, 29);
            gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, px, py);
        }
        else{
            mirror_sprite_to_gfx((uint8_t *)down_knight + 2, sprite_buffer, 13, 28);
            gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, px, py+1); 
        }
    }
    else if(player.faced_right == false){
        if(player.facing_up == true){
            gfx_TransparentSprite(up_knight, px, py);
        }
        else{
            gfx_TransparentSprite(down_knight, px, py+1);
        }
    }
    anim_timer += 1;
    // Drawing nail.
    gfx_SetTransparentColor(0);
    if(player.is_attacking == true){
        if(player.facing_right){mirror_sprite_to_gfx((uint8_t *)attack_knights_tiles[player.attack_frame] + 2, sprite_buffer, ATTACK_W, ATTACK_H); gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, px + 16, py);}
        else if(player.facing_left){gfx_TransparentSprite(attack_knights_tiles[player.attack_frame], px - 27, py);}
        else if(player.facing_up){gfx_TransparentSprite(attack_knights_up_tiles[player.attack_frame], px, py - ATTACK_UPDOWN_H);}
        else if(player.facing_down){gfx_TransparentSprite(attack_knights_down_tiles[player.attack_frame], px, py + 54 - ATTACK_UPDOWN_H);}
    }
    if(attack_timer >= ATTACK_TIME){
        attack_timer = 0;
        player.attack_frame += 1;
    }
    if(player.is_attacking == true){attack_timer += 1;}
    if(player.attack_frame >= ATTACK_FRAMES){
        player.attack_frame = 0;
        player.is_attacking = false;
    }
    // Drawing spell.
    for(int i = 0; i < spirit_count; i++){
        int sx = spirit[i].x >> BIT_SHIFT;
        int sy = spirit[i].y >> BIT_SHIFT;
        if(spirit_count > 0){
            if(spirit[i].spell_faced_right == true){
                gfx_TransparentSprite(vengefull_spirit_tiles[player.spirit_frames], sx , sy);
                spirit[i].x += SPIRIT_SPEED;
            }
            else if(spirit[i].spell_faced_right == false){
                mirror_sprite_to_gfx((uint8_t *)vengefull_spirit_tiles[player.spirit_frames] + 2, sprite_buffer, SPIRIT_W, SPIRIT_H);
                gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, sx , sy);
                spirit[i].x -= SPIRIT_SPEED;
            }
            if((sx < -SPIRIT_W) || (sx > 320 + SPIRIT_W)){
                spirit[i] = spirit[spirit_count - 1];
                spirit_count--;
                i--;
            }
        }
    }
    if(player.spirit_timer <= 5){
        player.spirit_timer += 1;
    }
    else{
        player.spirit_frames += 1;
        if(player.spirit_frames >= 2){
            player.spirit_frames = 0;
        }
        player.spirit_timer = 0;
    }
    // Drawing soul/masks.
    if(player.soul == 0){gfx_TransparentSprite(soul_container_tiles[0], 0, 0);}
    if(player.soul == 11){gfx_TransparentSprite(soul_container_tiles[1], 0, 0);}
    if(player.soul == 22){gfx_TransparentSprite(soul_container_tiles[2], 0, 0);}
    if(player.soul == 33){gfx_TransparentSprite(soul_container_tiles[3], 0, 0);}
    if(player.soul == 44){gfx_TransparentSprite(soul_container_tiles[4], 0, 0);}
    if(player.soul == 55){gfx_TransparentSprite(soul_container_tiles[5], 0, 0);}
    if(player.soul == 66){gfx_TransparentSprite(soul_container_tiles[6], 0, 0);}
    if(player.soul == 77){gfx_TransparentSprite(soul_container_tiles[7], 0, 0);}
    if(player.soul == 88){gfx_TransparentSprite(soul_container_tiles[8], 0, 0);}
    if(player.soul >= 99){gfx_TransparentSprite(soul_container_tiles[9], 0, 0);}

    if(player.healt <= 1){
        gfx_SetColor(3);
        gfx_SetPixel(45, 7);
        gfx_SetPixel(45, 8);
        gfx_SetPixel(46, 7);
        gfx_SetPixel(46, 8);
        gfx_SetPixel(47, 7);
        gfx_SetPixel(47, 8);
        gfx_SetPixel(48, 7);
        gfx_SetPixel(48, 8);
        gfx_SetPixel(49, 7);
        gfx_SetPixel(49, 8);
        gfx_SetPixel(50, 7);
        gfx_SetPixel(50, 8);
    }
    uint8_t mask_x = 35;
    int shown = player.healt + (player.mask_anim_active ? 1 : 0);
    for(int i = 0; i < shown; i++){
        bool is_last = (i == shown - 1);
        if (is_last && player.mask_anim_active){
            gfx_TransparentSprite(masks_tiles[player.mask_anim_frame], mask_x, 0);
            
        } else {
            gfx_TransparentSprite(masks_tiles[0], mask_x, 0);
        }
        mask_x += 16;
    }
    if (player.mask_anim_active){
        player.mask_anim_timer++;
        if (player.mask_anim_timer >= MASK_ANIM_SPEED){
            player.mask_anim_timer = 0;
            player.mask_anim_frame++;
            if (player.mask_anim_frame >= MASK_FRAMES){
                player.mask_anim_frame = 0;
                player.mask_anim_active = false;
            }
        }
    }
    // Drawing heal.
    if(player.heal_1){gfx_TransparentSprite(healing_tiles[0], px - 3, py);}
    if(player.heal_2){gfx_TransparentSprite(healing_tiles[1], px - 3, py);}
    if(player.heal_3){gfx_TransparentSprite(healing_tiles[2], px - 3, py); player.heal_1 = false; player.heal_2 = false; player.heal_3 = false;}
    // Drawing Hit-Particles.
    if(hornet.lives == true){
        for(int i = 0; i < H_MAX_HIT_PARTICLES; i++){
            if(h_hit_particles[i].active){
                h_hit_particles[i].x += h_hit_particles[i].vx;
                h_hit_particles[i].y += h_hit_particles[i].vy;
                h_hit_particles[i].life--;
                gfx_TransparentSprite(white_particle, h_hit_particles[i].x >> BIT_SHIFT, h_hit_particles[i].y >> BIT_SHIFT);
                if(h_hit_particles[i].life <= 0){
                    h_hit_particles[i].active = false;
                }
            }
        }
    }

    for(int i = 0; i < MAX_SPIRIT_PARTICLES; i++){
        if(spirit_particles[i].active){
            spirit_particles[i].x += spirit_particles[i].vx;
            spirit_particles[i].y += spirit_particles[i].vy;
            spirit_particles[i].life--;
            gfx_TransparentSprite(white_particle, spirit_particles[i].x >> BIT_SHIFT, spirit_particles[i].y >> BIT_SHIFT);
            if(spirit_particles[i].life <= 0){
                spirit_particles[i].active = false;
            }
        }
    }
    for(int i = 0; i < MAX_PLAYER_PARTICLES; i++){
        if(player_particles[i].active){
            player_particles[i].x += player_particles[i].vx;
            player_particles[i].y += player_particles[i].vy;
            player_particles[i].life--;
            gfx_TransparentSprite(black_particle, player_particles[i].x >> BIT_SHIFT, player_particles[i].y >> BIT_SHIFT);
            if(player_particles[i].life <= 0){
                player_particles[i].active = false;
            }
        }
    }
}
// Death.
#define DEATH_W 37
#define DEATH_H 29
#define DEATH_TIME 3
#define DEATH_FRAMES 10
bool died = false;
bool death_on_ground = false;
bool death_started = false;
uint8_t death_frame = 0;
uint8_t death_timer = 0;
int death_x = 0;
int death_y = 0;
int death_vel_y = 0;
void Death_Reset(){ 
    gfx_Sprite(background_right, 160, 0);
    gfx_Sprite(background_left, 0, 0);
    gfx_SetTransparentColor(223);

    if(death_started == false){
        death_x = player.x >> BIT_SHIFT;
        death_y = player.y;
        death_vel_y = 0;
        death_started = true;
    }

    if(death_on_ground == false){
        death_vel_y += GRAVITY;
        death_y += death_vel_y;
        if(death_y >= GROUND_Y){
            death_y = GROUND_Y;
            death_vel_y = 0;
            death_on_ground = true;
        }

        int dy = death_y >> BIT_SHIFT;
        if(player.faced_right == true){
            mirror_sprite_to_gfx((uint8_t *)jump_knights_tiles[0] + 2, sprite_buffer, JUMP_KNIGHT_W, JUMP_KNIGHT_H);
            gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, death_x, dy);
        }
        else{
            gfx_TransparentSprite(jump_knights_tiles[0], death_x, dy);
        }
        return;
    }

    int dy = death_y >> BIT_SHIFT;
    if(player.faced_right == true){
        gfx_SetTransparentColor(0);
        mirror_sprite_to_gfx((uint8_t *)death_tiles[death_frame] + 2, sprite_buffer, DEATH_W, DEATH_H);
        gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, death_x, dy);
    }
    else{
        gfx_SetTransparentColor(0);
        gfx_TransparentSprite(death_tiles[death_frame], death_x, dy);
    }

    death_timer += 1;
    if(death_timer >= DEATH_TIME){
        death_timer = 0;
        death_frame += 1;
    }

    if(death_frame >= DEATH_FRAMES){
        home_screen = true;
        gfx_SetTransparentColor(0);
    }
}
// Reset.
void Reset(){
    // Player.
    player = (Player){
        .x = 250 << BIT_SHIFT,
        .y = GROUND_Y,
        .vel_x = 0,
        .vel_y = 0,
        .on_ground = true,
        .facing_right = false,
        .facing_left = true,
        .facing_up = false,
        .facing_down = false,
        .faced_right = false,
        .state = IDLE,
        .anim_frame = 0,
        .attack_frame = 0,
        .is_attacking = false,
        .attack_cooldown = 0,
        .is_spelling = false,
        .soul = 0,
        .healt = 5,
        .mask_anim_active = false,
        .mask_anim_frame = 0,
        .mask_anim_timer = 0,
        .invic = false,
        .invic_timer = 0,
        .spirit_frames = 0,
        .spirit_timer = 0,
        .heal_1 = false,
        .heal_2 = false,
        .heal_3 = false,
        .is_healing = false,
        .heal_timer = 0,
        .pogoed = false
    };

    // Hornet.
    hornet = (Enemy){
        .x = 100 << BIT_SHIFT,
        .y = GROUND_Y,
        .vel_x = 0,
        .vel_y = 0,
        .state = H_IDLE,
        .facing_right = true,
        .anim_frame = 0,
        .anim_timer = 0,
        .healt = 225,
        .staggerd = false,
        .attack = AIR_LUNGE,
        .attack_done = false,
        .target_x = 0,
        .on_ground = true,
        .frames = 0,
        .lives = true,
        .first_frames = 45,
        .throw_frame = 0,
        .TS_frame = 0,
        .sleep_timer = 0,
        .last_attack = AIR_LUNGE
    };

    // Gravity.
    disable_gravity = false;

    // DASH.
    dash_check1 = false;
    dash_check2 = false;

    // THROW.
    throw_check1 = false;
    throw_check2 = false;
    throw_check3 = false;
    throw_check4 = false;
    throw_check5 = false;
    throw_check6 = false;
    throw_check7 = false;
    throw_timer = 0;
    projectile_timer = 0;

    // Projectile.
    projectile = (Projectile){
        .x = 0,
        .y = 0,
        .facing_right = false,
        .is_active = false,
        .vel_x = 0,
        .target_x = 0,
        .wait_frames = WAIT_FRAMES,
        .frame = 0
    };
    projectile_check = false;
    projectile_check2 = false;

    // REGULAR JUMP.
    jump_check1 = false;
    jump_check2 = false;
    jump_force = 0;
    air_side_force = 0;
    dx = 0;
    dy = 0;

    // THREAD STORM.
    TS_frames_n = 0;
    TS_check1 = false;
    TS_check2 = false;
    TS_check3 = false;
    TS_check4 = false;
    TS_check5 = false;
    TS_check6 = false;

    // AIR LUNGE.
    air_check1 = false;
    air_check2 = false;
    air_check3 = false;
    air_check4 = false;
    air_check5 = false;
    air_check6 = false;

    // Spells.
    spirit_count = 0;
    for(int i = 0; i < MAX_SPIRITS; i++){spirit[i] = (Spell){0};}

    // Particles.
    for(int i = 0; i < H_MAX_HIT_PARTICLES; i++){h_hit_particles[i].active = false;}
    for(int i = 0; i < MAX_SPIRIT_PARTICLES; i++){spirit_particles[i].active = false;}
    for(int i = 0; i < MAX_PLAYER_PARTICLES; i++){player_particles[i].active = false;}
    
    // Animation timers.
    anim_timer = 0;
    attack_timer = 0;

    // Palette effects.
    hornet_flash = 0;
    knight_flash = 0;
    gfx_SetPalette(hornetpalette, sizeof_hornetpalette, HORNET_PAL_START);
    gfx_SetPalette(knightpalette, sizeof_knightpalette, KNIGHT_PAL_START);
    gfx_SetTransparentColor(0);

    // Death.
    died = false;
    death_on_ground = false;
    death_started = false;
    death_frame = 0;
    death_timer = 0;
    death_x = 0;
    death_y = 0;
    death_vel_y = 0;
}
// Homescreen.
#define NUM_PARTICLES 100
typedef struct {
    float x, y;
    float vx;
    bool active;
} particle_t;
particle_t particles[NUM_PARTICLES];
int particle_order[NUM_PARTICLES];
int particle_spawn_index = 0;
int particle_spawn_timer = 0;
void Shuffle_Particle_Order(void){
    for(int i = 0; i < NUM_PARTICLES; i++){
        particle_order[i] = i;
    }
    for(int i = NUM_PARTICLES - 1; i > 0; i--){
        int j = rand() % (i + 1);
        int tmp = particle_order[i];
        particle_order[i] = particle_order[j];
        particle_order[j] = tmp;
    }
}

bool prev_up_key = false;
bool prev_down_key = false;
typedef struct {
    int x, y;
    bool pos1, pos2, pos3;
} Marker;
Marker marker = {
    .x = 119,
    .y = 142,
    .pos1 = true,
    .pos2 = false,
    .pos3 = false
};
void Home_Screen(){
    gfx_Sprite(hs_left, 0, 0);
    gfx_Sprite(hs_right, 160, 0);
    particle_spawn_timer++;
    if(particle_spawn_timer >= 16){
        particle_spawn_timer = 0;
        int slot = particle_order[particle_spawn_index];
        if(!particles[slot].active){
            particles[slot].active = true;
            particles[slot].x = -4.0f;
            particles[slot].y = 2 + (rand() % (230 - 2 + 1));
            particles[slot].vx = 0.35f + (rand() % 21) / 100.0f;
        }
        particle_spawn_index++;
        if(particle_spawn_index >= NUM_PARTICLES){
            particle_spawn_index = 0;
            Shuffle_Particle_Order();
        }
    }                
    for(int i = 0; i < NUM_PARTICLES; i++){
        if(particles[i].active){
            particles[i].y += 0.075f;
            particles[i].x += particles[i].vx;
            gfx_TransparentSprite(hs_effects, (int)particles[i].x, (int)particles[i].y);
            if(particles[i].x >= 320 || particles[i].y < 0){
                particles[i].active = false;
            }
        }
    }
   
    gfx_TransparentSprite(new_hs_logo, 38, 25);
    gfx_TransparentSprite(attuned, 131, 142);
    if(ascended_menu == true){gfx_TransparentSprite(ascended, 128, 157);}
    if(radiant_menu == true){gfx_TransparentSprite(radiant, 133, 172);}
    if(thanks_menu == true){
        gfx_SetTextFGColor(1);
        gfx_SetTextXY(95, 185);
        gfx_PrintString("Thanks For Playing!");
        gfx_SetTextXY(102, 195);
        gfx_PrintString("Game by: Finnooo8");
    }

    bool up_key = kb_IsDown(kb_KeyUp);
    bool down_key = kb_IsDown(kb_KeyDown);
    
    if((marker.pos1 == true) && (ascended_menu == true) && (down_key && !prev_down_key )){marker.x = 116, marker.y = 157; marker.pos2 = true; marker.pos1 = false; marker.pos3 = false;}
    else if((marker.pos2 == true) && (radiant_menu == true) && (down_key && !prev_down_key )){marker.x = 121, marker.y = 172; marker.pos2 = false; marker.pos1 = false; marker.pos3 = true;}
    else if((marker.pos3 == true) && (up_key && !prev_up_key )){marker.x = 116, marker.y = 157; marker.pos2 = true; marker.pos1 = false; marker.pos3 = false;}
    else if((marker.pos2 == true) && (up_key && !prev_up_key )){marker.x = 119, marker.y = 142; marker.pos2 = false; marker.pos1 = true; marker.pos3 = false;}
    prev_up_key = up_key;
    prev_down_key = down_key;

    gfx_TransparentSprite(home_screen_option_marker, marker.x, marker.y);
    mirror_sprite_to_gfx((uint8_t *)home_screen_option_marker + 2, sprite_buffer, 10, 10);
    if(marker.pos1 == true){gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, marker.x + 71, marker.y);}
    else if(marker.pos2 == true){gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, marker.x + 76, marker.y);}
    else if(marker.pos3 == true){gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, marker.x + 67, marker.y);}
    
    if(kb_IsDown(kb_KeyEnter)){
        if(marker.pos1 == true){doing_attuned = true; doing_ascended = false; doing_radiant = false;}
        else if(marker.pos2 == true){doing_attuned = false; doing_ascended = true; doing_radiant = false;}
        else if(marker.pos3 == true){doing_attuned = false; doing_ascended = false; doing_radiant = true;}
        home_screen = false;
        Reset();
    }
}

// Functions that need other functions to function.
void Player_Input(){
    // Movement.
    int px = player.x >> BIT_SHIFT;
    int py = player.y >> BIT_SHIFT;
    int hx = hornet.x >> BIT_SHIFT;
    int hy = hornet.y >> BIT_SHIFT;
    player.vel_x = 0;
    if(kb_IsDown(kb_KeyRight)){player.vel_x = PLAYER_SPEED; player.faced_right = true; player.facing_right = true; player.facing_left = false; player.facing_up = false; player.facing_down = false;}
    else if(kb_IsDown(kb_KeyLeft)){player.vel_x = -PLAYER_SPEED; player.faced_right = false; player.facing_left = true; player.facing_right = false; player.facing_up = false; player.facing_down = false;}
    else if(kb_IsDown(kb_KeyUp)){player.facing_up = true; player.facing_left = false; player.facing_right = false; player.facing_down = false;}
    else if(kb_IsDown(kb_KeyDown)){player.facing_down = true; player.facing_left = false; player.facing_up = false; player.facing_right = false;}

    if((kb_IsDown(kb_KeyRight)) && (kb_IsDown(kb_KeyDown))){player.facing_down = true; player.facing_left = false; player.facing_right = false; player.vel_x = PLAYER_SPEED; player.faced_right = true;}
    if((kb_IsDown(kb_KeyLeft)) && (kb_IsDown(kb_KeyDown))){player.facing_down = true; player.facing_left = false; player.facing_right = false; player.vel_x = -PLAYER_SPEED; player.faced_right = false;}
    if((kb_IsDown(kb_KeyRight)) && (kb_IsDown(kb_KeyUp))){player.facing_down = false; player.facing_left = false; player.facing_right = false; player.facing_up = true; player.vel_x = PLAYER_SPEED; player.faced_right = true;}
    if((kb_IsDown(kb_KeyLeft)) && (kb_IsDown(kb_KeyUp))){player.facing_down = false; player.facing_left = false; player.facing_right = false; player.facing_up = true; player.vel_x = -PLAYER_SPEED; player.faced_right = false;}

    if((kb_IsDown(kb_Key2nd)) && (player.on_ground == true)){
        player.vel_y = PLAYER_JUMP_FORCE;
        player.on_ground = false;
    }
    // Nail en Spells.
    static bool alpha_was_down = false;
    bool alpha_down = kb_IsDown(kb_KeyAlpha);
    if((kb_IsDown(kb_KeyAlpha)) && (player.is_attacking == false) && (player.attack_cooldown == 0)&& (alpha_down == true && alpha_was_down == false)){
        player.is_attacking = true;
        player.pogoed = false;
        player.attack_cooldown = P_ATTACK_COOLDOWN;
        if(Player_Attacking_Hornet() == true){
            player.soul += 11;
            if(player.soul >= 99){player.soul = 99;}
            hornet.healt -= 5;
            hornet_flash = PALETTE_DROWN_FRAMES;
            gfx_SetPalette(white_pal, sizeof(white_pal), HORNET_PAL_START);
            H_Spawn_Hit_Particles(hx + 18, hy + 18);
            if(player.on_ground == true){
                if(player.faced_right == true){
                    player.vel_x = -KNOCKBACK;
                }
                else if(player.faced_right == false){
                    player.vel_x = KNOCKBACK;
                }
            }
        }
    }
    if((Player_Hornet_Colliding() == true) && (player.invic == false)){
        if(doing_attuned == true){if(player.healt > 0){player.healt -= 1;}}
        else if(doing_ascended == true){
            if(player.healt == 1){
                player.healt -= 1;
            }
            else{player.healt -= 2;}
        }
        else if(doing_radiant == true){player.healt -= 5;}
        player.mask_anim_active = true;
        player.mask_anim_frame = 0;
        player.mask_anim_timer = 0;
        player.invic = true;
        player.invic_timer = 0;
        
        knight_flash = PALETTE_DROWN_FRAMES;
        gfx_SetPalette(black_pal, sizeof(black_pal), KNIGHT_PAL_START);
        Player_Particles(px + 3, py + 10);
    }
    if(player.invic == true){
        player.invic_timer += 1;
        if(player.invic_timer == P_INVIC_FRAMES){
            player.invic = false;
            player.invic_timer = 0;
        }
    }
    if(player.healt <= 0){died = true;}
    alpha_was_down = alpha_down;
    if(player.attack_cooldown > 0){
        player.attack_cooldown -= 1;
    }
    if((Player_Attacking_Hornet() == true) && (py < hy) && (player.is_attacking == true) && (player.facing_down == true) && (player.pogoed == false)){
        player.vel_y = PLAYER_POGO_FORCE;
        player.on_ground = false;
        player.pogoed = true;
    }
    if((Player_Attacking_Projectile() == true) && (player.facing_down == true) && (player.pogoed == false) && (py < (projectile.y >> BIT_SHIFT))){
    player.vel_y = PLAYER_POGO_FORCE;
    player.on_ground = false;
    player.pogoed = true;
    }
    player.is_spelling = false;
    static bool math_was_down = false;
    bool math_down = kb_IsDown(kb_KeyMath);
    if((kb_IsDown(kb_KeyMath)) && (player.is_spelling == false) && (math_down == true && math_was_down == false) && (player.soul >= 33)){
        if(spirit_count < MAX_SPIRITS){
            player.is_spelling = true;
            player.soul -= 33;
            spirit[spirit_count].x = player.x;
            spirit[spirit_count].y = player.y;
            spirit[spirit_count].hit = false;
            if(player.faced_right == true){
                spirit[spirit_count].spell_faced_right = true;
                Spirit_Particles(px + 3, py + 10);
            }
            else{
                spirit[spirit_count].spell_faced_right = false;
                Spirit_Particles(px + 6, py + 13);
            }
            spirit_count += 1;
            if(player.on_ground == true){
                if(player.faced_right == true){
                    player.vel_x = -KNOCKBACK;
                }
                else if(player.faced_right == false){
                    player.vel_x = KNOCKBACK;
                }
            }
        }
    }
    math_was_down = math_down;
    if(Player_Spelling_Hornet() == true){
        hornet_flash = PALETTE_DROWN_FRAMES;
        gfx_SetPalette(white_pal, sizeof(white_pal), HORNET_PAL_START);
        H_Spawn_Hit_Particles(hx + 18, hy + 18);
        hornet.healt -= 15;
    }
    if(hornet_flash > 0){
        hornet_flash--;
        if(hornet_flash == 0){
            gfx_SetPalette(hornetpalette, sizeof_hornetpalette, HORNET_PAL_START);
        }
    }
    if(knight_flash > 0){
        knight_flash--;
        if(knight_flash == 0){
            gfx_SetPalette(knightpalette, sizeof_knightpalette, KNIGHT_PAL_START);
        }
    }
    // Healing.
    bool heal_key = kb_IsDown(kb_KeyMode);
    if (heal_key == true && player.is_healing == false && player.soul >= HEAL_SOUL_COST && player.healt < 5 && player.on_ground == true && player.vel_x == 0 && player.is_attacking == false){
        player.is_healing = true;
        player.heal_timer = 0;
    }
    if (player.is_healing == true) {
        bool moved = (kb_IsDown(kb_KeyLeft) || kb_IsDown(kb_KeyRight) || kb_IsDown(kb_Key2nd) || kb_IsDown(kb_KeyUp) || kb_IsDown(kb_KeyDown) || player.is_spelling == true);
        bool got_hit = player.mask_anim_active;
        if (heal_key == false || moved == true || got_hit == true || player.on_ground == false){
            player.is_healing = false;
            player.heal_timer = 0;
            player.heal_1 = false;
            player.heal_2 = false;
            player.heal_3 = false;
        } else {
            player.heal_timer++;
            if ((player.heal_timer >= HEAL_DURATION / 3 * 1) && (player.heal_1 == false) && (moved == false)){
                player.soul -= HEAL_SOUL_COST / 3 * 1;
                player.heal_1 = true;
            }
            moved = (got_hit == true || kb_IsDown(kb_KeyLeft) || kb_IsDown(kb_KeyRight) || kb_IsDown(kb_Key2nd) || kb_IsDown(kb_KeyUp) || kb_IsDown(kb_KeyDown) || player.is_spelling == true);
            if(moved == true){player.heal_1 = false;}
            if ((player.heal_timer >= HEAL_DURATION / 3 * 2) && (player.heal_2 == false) && (moved == false)){
                player.soul -= HEAL_SOUL_COST / 3 * 1;
                player.heal_2 = true;
            }
            moved = (got_hit == true || kb_IsDown(kb_KeyLeft) || kb_IsDown(kb_KeyRight) || kb_IsDown(kb_Key2nd) || kb_IsDown(kb_KeyUp) || kb_IsDown(kb_KeyDown) || player.is_spelling == true);
            if(moved == true){player.heal_1 = false; player.heal_2 = false;}
            if ((player.heal_timer >= HEAL_DURATION) && (moved == false)){
                player.soul -= HEAL_SOUL_COST / 3 * 1;
                player.is_healing = false;
                player.heal_timer = 0;
                player.heal_3 = true;
                if (player.healt < 5) player.healt += 1;
            }
        }
    }
    
    // Bounds and others.
    if(player.vel_x != 0){player.state = WALK;}
    else{player.state = IDLE;}
    if(player.on_ground == false){player.state = JUMP;}

    player.vel_y += GRAVITY;
    player.x += player.vel_x;
    player.y += player.vel_y;

    if(player.y > GROUND_Y){
        player.y = GROUND_Y;
        player.vel_y = 0;
        player.on_ground = true;
    }
    if(player.x < BORDER_LEFT){player.x = BORDER_LEFT;}
    if(player.x > BORDER_RIGHT){player.x = BORDER_RIGHT;}
}
// FPS.
clock_t fps_timer;
int fps_frames = 0;
int fps = 0;
// Main.
int main(){
    Load_Game();
    srand(clock());
    gfx_Begin();
    if (!BGLEFT_init() || !BGRIGHT_init() || !HSLEFT_init() || !HSRIGHT_init()) {
        gfx_End();
        return 1;   // appvar missing on the calculator
    }
    gfx_SetPalette(mypalette, sizeof_mypalette, 0);
    gfx_SetPalette(bgpalette, sizeof_bgpalette, 96);
    gfx_SetPalette(hspalette, sizeof_hspalette, 192);
    gfx_SetPalette(knightpalette, sizeof_knightpalette, 223);
    gfx_SetPalette(hornetpalette, sizeof_hornetpalette, 238);

    for(int i = 0; i < HORNET_PAL_COUNT; i++){white_pal[i] = 0xFFFF;}
    for(int i = 0; i < KNIGHT_PAL_COUNT; i++){black_pal[i] = 0x0000;}

    gfx_SetTransparentColor(0);
    gfx_SetDrawBuffer();
    fps_timer = clock();

    Shuffle_Particle_Order();

    while (true){
        clock_t frame_start = clock();

        kb_Scan();
        if (kb_IsDown(kb_KeyClear)){gfx_End(); exit(0);}
        ////////////////////////////////////////////////////////////////////////////////////////////
        if(home_screen == true){
            Home_Screen();
        }
        else{
            if(died == false){
                Drawing_All();
                Player_Input();
                if(hornet.first_frames > 0){
                    hornet.first_frames -= 1;
                }
                else{
                    Hornet_AI();
                }
            }
            else{
                Death_Reset();
            }
        }        
        //////////////////////////////////////////////////////////////////////////////////////////////
        // Draw FPS and SwapDraw.
         fps_frames++;
        clock_t now = clock();
        if (now - fps_timer >= CLOCKS_PER_SEC) {
            fps = fps_frames;
            fps_frames = 0;
            fps_timer = now;
        }
        clock_t elapsed = clock() - frame_start;
        clock_t target = CLOCKS_PER_SEC / 30;
        gfx_SetTextXY(260, 0);
        gfx_PrintString("FPS: ");
        gfx_PrintInt(fps, 2);
        gfx_SwapDraw();
        if (elapsed < target) {
            delay((uint16_t)((target - elapsed) * 1000 / CLOCKS_PER_SEC));
        } 
    }
    gfx_End();
    return 0;
}

// NOTES.

// to run main = C:\CEdev-Windows\CEdev\bin\make.exe
// to run yaml = C:/CEdev-Windows/CEdev/bin/convimg.exe
// to run mover = .\mover.bat

// for sprite anim = gfx_TransparentSprite(sprite_tiles[sprite_frame], ix, iy);
// for sprite = gfx_Sprite(sprite, x, y);

//uint8_t sprite_buffer[2 + biggest_sprite_W * biggest_sprite_H];
//mirror_sprite_to_gfx((uint8_t *)sprite_tiles[sprite_frame] + 2, sprite_buffer, sprite_W, sprite_H);
//gfx_TransparentSprite((gfx_sprite_t *)sprite_buffer, ix, iy);