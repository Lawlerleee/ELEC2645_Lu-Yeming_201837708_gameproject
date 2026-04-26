#include "Game_2.h"
#include "InputHandler.h"
#include "LCD.h"
#include "Joystick.h"
#include "Buzzer.h"
#include "stm32l4xx_hal.h"
#include <stdio.h>
// added rng.h to use hardware RNG like teacher's code 
#include "rng.h"
extern ST7789V2_cfg_t cfg0;
extern Joystick_cfg_t joystick_cfg;
extern Joystick_t joystick_data;
extern Buzzer_cfg_t buzzer_cfg;
// added hrng extern so we can call HAL_RNG_GenerateRandomNumber 
extern RNG_HandleTypeDef hrng;

// PLAY AREA
#define SCREEN_W   240
#define SCREEN_H   240
#define HUD_H      20
#define PLAY_TOP   20
#define PLAY_BOT   215

// CROSSHAIR
#define XHAIR_ARM  6
#define XHAIR_GAP  2

// TARGETS
#define MAX_TARGETS      3
#define T_MIN_R          8
#define T_LIFETIME_MS    3000

// *** CHANGED: added MAX_SPAWN_TRIES like teacher's Place_Target function
//     to prevent infinite loop if screen is full ***
#define MAX_SPAWN_TRIES  100

// GAME TIMING
#define GAME_MS         60000
#define FRAME_MS        30
#define MOVE_START_MS   30000

// SCORE LIMITS  *** CHANGED: added overflow protection ***
// int16_t max is 32767, so cap at 30000 to be safe
#define SCORE_MAX   30000
#define SHOTS_MAX   255
#define HITS_MAX    255

//Rocker sensitivity
#define JOY_MAX_SPEED  6
// GUN SPRITES  24x24  (from kenney.nl)
// 255=transparent
#define GUN_W   24
#define GUN_H   24

// Gun 1 - pistol (tile_0001)
static const uint8_t GUN1[GUN_H*GUN_W] = 
{
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255, 12, 12, 12, 12,255,255,255,  8,  9,  9,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255, 12, 12, 12, 12,  8,  8,  8,  8,  9,  8, 12,255,255,255,255,255,255,255,
  255,255,255,255,255,255, 12, 12, 13, 12,  8,  8,  9,  8, 13,  9, 12, 12,255,255,255,255,255,255,
  255,255,255,255,255,255, 12, 12, 12,  7,  7, 13, 13, 13, 13, 13, 12, 12,255,255,255,255,255,255,
  255,255,255,255,255,255, 12, 12,  1,  7,  7, 12, 12,  8,  8,  8, 12, 12,255,255,255,255,255,255,
  255,255,255,255,255,255, 12, 12,  7,  1, 12, 12, 12, 12, 12, 12, 12, 12,255,255,255,255,255,255,
  255,255,255,255,255,255,255, 12, 12, 12, 12, 12,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255, 12, 12, 12, 12,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
};

// Gun 2 - shotgun (tile_0003)
static const uint8_t GUN2[GUN_H*GUN_W] = 
{
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255, 12, 12, 12, 12, 12, 12, 12, 12,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255, 12, 12,  8,  8,  8,  8,  8, 12,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,  8,  8,  1, 13, 13, 13, 13,  1,  8,  9,255,255,255,255,255,255,255,
  255,255,255,255,255, 12, 12,  8,  8,  1, 13, 13, 13, 13,  1,  8,  8,  9,  9,  8,  9, 12, 12,255,
  255,255,  9, 12,255, 12,  8,  8,  8,  8, 13, 13, 13, 13,  8,  8,  8,  8,  8,  8,  8,  9, 12,255,
  255, 12, 12, 12, 12, 12, 13, 13,  7, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 12, 12,255,
  255, 12, 12,  7,  7,  7, 13, 13,  1,  1,  7,  7,  7,  7, 13, 13, 13, 13, 13, 13, 13, 12, 12,255,
  255, 12, 12,  7,  7,  7,  7,  7,  7,  7,  7,  7,  7,  7, 12,  8,  8,  8,  8,  8, 12, 12, 12,255,
  255, 12, 12,  7,  7,  7,  7,  7,  7,  7, 12, 13, 12, 12, 12,  8,  8,  9, 12, 12, 12, 12, 12,255,
  255, 12, 12,  7,  7, 12, 12,  7,  7, 13, 13,  8,  8,  9,  8,255,255,255,255,255,255,255,255,255,
  255,255, 12, 12, 12, 12, 12, 12, 12, 12, 12,  8,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255, 12, 12, 12, 12, 12, 12, 12, 12,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
};

// Gun 3 - SMG (tile_0005)
static const uint8_t GUN3[GUN_H*GUN_W] = 
{
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255, 12, 12, 12,  8, 12,255,255,255,255,255, 12, 12, 12,255,255,255,
  255,255,255,255,255,255,255, 12, 12, 12,  8,  8,  8,  8,  8,  9,  8,  8,  9,  8,  9, 12,255,255,
  255,255,255, 12, 12, 12,  8,  8,  8, 13, 13,  9, 13,  8,  8,  8,  8,  8,  8, 13,  8,  9,255,255,
  255,255, 12, 12, 12, 12, 12, 13,  1,  1,  1,  1,  1,  1, 13, 13, 13, 13, 13, 13, 12, 12,255,255,
  255,255, 12, 12,  7,  7,  7, 13,  1,  7,  1,  1,  1,  1, 13,  7,  7,  7,  7, 13, 12, 12,255,255,
  255,255, 12, 12,  7,  7,  7, 13, 13, 13, 13, 13, 13, 13, 12,  7,  7,  7,  7, 12, 12, 12,255,255,
  255,255, 12, 12,  7,  7,  7, 12, 12,  7, 13, 12, 13, 13,  8, 12, 12, 12, 12, 12, 12, 12,255,255,
  255,255, 12, 12, 12, 12, 12, 12, 12,  7,  7, 12, 13, 13, 13,  8,  8, 12, 12, 12,255,255,255,255,
  255,255,255, 12, 12, 12, 12, 12, 12,  7,  7, 12, 12, 13, 13, 13,  8, 12,255,255,255,255,255,255,
  255,255,255,255,255,255,255, 12, 12, 12, 12, 12, 12,  8, 13, 13, 12, 12,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255, 12, 12, 12, 12, 12, 12,  8,  9, 12, 12,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255, 12, 12,255, 12,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
  255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,
};

// A new dataset named "GunDef" was defined for the purpose of filling in specific values later.
typedef struct 
{
    const uint8_t*sprite;
    const char*name;
    uint16_t cooldown_ms;
} GunDef ;
//Fill in the specific data according to the above structure
static const GunDef GUNS[3] = 
{
    { GUN1, "PISTOL",  300},
    { GUN2, "SHOTGUN", 600},
    { GUN3, "SMG",     150},
};
#define NUM_GUNS 3

#define GUN_X      10
#define GUN_Y      140
#define RECOIL_PX    4

// TARGET TYPES（colors, size...)
typedef struct 
{ 
    uint8_t colour; 
    uint8_t points; 
    uint8_t weight; 
    uint8_t max_r; 
} TType;
static const TType TT[] = 
{
    { 2,  50, 1,  8 },
    { 14, 20, 3, 14 },
    { 5,  30, 2, 12 },
    { 4,  10, 5, 18 },
};
#define N_TYPES  4
#define W_TOTAL  11

// STRUCTS
typedef struct 
{
    int16_t x, y, r;
    uint16_t ti, active;
    uint32_t born;
    int16_t vx, vy;
} Target;

typedef struct 
{
    int16_t  cx, cy;
    int16_t  score;
    uint16_t  hits, shots;
    uint32_t t_start, t_spawn, t_last_shot;
    uint32_t spawn_ms;
    Target   tgt[MAX_TARGETS];
    int16_t   recoil;
    uint16_t  gun_idx;
    uint16_t  warned;
} GS;
//By generating random numbers to determine the large radius of the target ball, the size of the ball can be determined.
static uint16_t Random_U16(uint16_t max) 
{
    uint32_t rnd = 0;
    HAL_RNG_GenerateRandomNumber(&hrng, &rnd);
    if (max == 0) return 0;//Zero protection
    return (uint16_t)(rnd % (uint32_t)max);
}

static int16_t Rnd_Range(int16_t low, int16_t high) 
{
    if (high <= low) return low;  // boundary check
    return low + (int16_t)(Random_U16((uint16_t)(high - low + 1)));
}

static uint8_t Circles_Overlap(int16_t x1, int16_t y1, int16_t r1, int16_t x2, int16_t y2, int16_t r2) 
{
    int32_t dx = (int32_t)x2 - (int32_t)x1;
    int32_t dy = (int32_t)y2 - (int32_t)y1;
    int32_t dist_sq = (dx*dx) + (dy*dy);
    int32_t radii_sum = (int32_t)r1 + (int32_t)r2;
    return (dist_sq <= radii_sum * radii_sum) ? 1 : 0;
}

// The aiming lines around the picture
static void xhair(int16_t x, int16_t y, uint8_t c) {
    LCD_Draw_Line((uint16_t)(x-XHAIR_ARM),(uint16_t)y,(uint16_t)(x-XHAIR_GAP),(uint16_t)y,c);
    LCD_Draw_Line((uint16_t)(x+XHAIR_GAP),(uint16_t)y,(uint16_t)(x+XHAIR_ARM),(uint16_t)y,c);
    LCD_Draw_Line((uint16_t)x,(uint16_t)(y-XHAIR_ARM),(uint16_t)x,(uint16_t)(y-XHAIR_GAP),c);
    LCD_Draw_Line((uint16_t)x,(uint16_t)(y+XHAIR_GAP),(uint16_t)x,(uint16_t)(y+XHAIR_ARM),c);
    LCD_Set_Pixel((uint16_t)x,(uint16_t)y, c?2:0);
}

static void draw_gun(GS *g) {//Receive the game status pointer, pass the address using *g instead of directly passing the value
    uint16_t gy = (uint16_t)(GUN_Y + g->recoil);
    LCD_Draw_Sprite_Scaled(GUN_X, gy, GUN_H, GUN_W, GUNS[g->gun_idx].sprite, 4);
}
static void erase_gun(GS *g, int16_t old_rc) {
    LCD_Draw_Rect(GUN_X, (uint16_t)(GUN_Y+old_rc), GUN_W*2+2, GUN_H*2+2, 0, 1);
}

static void draw_tgt(Target *t) {
    LCD_Draw_Circle((uint16_t)t->x,(uint16_t)t->y,(uint16_t)t->r, TT[t->ti].colour,1);
//Draw a filled circle. The color is retrieved from the TT[] table. The last parameter 1 indicates the filling.
    LCD_Draw_Circle((uint16_t)t->x,(uint16_t)t->y,(uint16_t)t->r, 1,0);
//Draw a white border. The final parameter 0 means that only the outline will be drawn without filling, making the target clearer.
}
static void erase_tgt(Target *t) {//Fill the circle with black to cover the target.
    LCD_Draw_Circle((uint16_t)t->x,(uint16_t)t->y,(uint16_t)(t->r+1),0,1);
}


static void hud(GS *g) {
    uint32_t past  = HAL_GetTick()-g->t_start;
    uint32_t rem = (past>=GAME_MS)?0:(GAME_MS-past)/1000;
    char buf[50];
    LCD_Draw_Rect(0,0,SCREEN_W,HUD_H,0,1);
    snprintf(buf,sizeof(buf),"SCR:%d",(int)g->score);
    LCD_printString(buf,2,3,7,1);//score
    snprintf(buf,sizeof(buf),"%ds",(int)rem);
    LCD_printString(buf,200,3,12,1);//time
    if(g->shots>0){
        int acc=((int)g->hits*100)/(int)g->shots;
        snprintf(buf,sizeof(buf),"ACC:%d%%",acc);
        LCD_printString(buf,88,3,15,1);//accuracy
    }
    LCD_printString((char*)GUNS[g->gun_idx].name, 150, 3, 5, 1);//type
}

static void spawn(GS *g) {
    for(uint8_t i=0; i<MAX_TARGETS; i++){
        if(g->tgt[i].active) continue;

        uint8_t tries = 0;//Try 100 times to find a suitable position to prevent an infinite loop from freezing.

        while(tries < MAX_SPAWN_TRIES) {  //Judgment can lead to the achievement of the goal.
            int16_t r  = Rnd_Range(T_MIN_R, TT[3].max_r);  // max possible radius, random radius
            int16_t nx = Rnd_Range(r+2, SCREEN_W-r-2);
            int16_t ny = Rnd_Range(PLAY_TOP+r+2, GUN_Y-r-4);//Random positions do not affect the HUD.

            // check collision with all existing targets before placing
            uint8_t collision = 0;
            for(uint8_t j=0; j<MAX_TARGETS; j++){
                if(!g->tgt[j].active) continue;
                if(j == i) continue;
                if(Circles_Overlap(nx, ny, r,
                                   g->tgt[j].x, g->tgt[j].y, g->tgt[j].r)){
                    collision = 1;
                    break;
                }
            }

            if(!collision){
                // Pick target type
                uint32_t roll = (uint32_t)Random_U16(W_TOTAL);
                uint32_t acc  = 0;
                uint8_t  ti   = 0;
                for(uint8_t j=0; j<N_TYPES; j++){
                    acc += TT[j].weight;
                    if(roll < acc){ ti=j; break; }
                }

                r = Rnd_Range(T_MIN_R, TT[ti].max_r); 
                 // re-pick r for chosen type， ensure high scores targets won't have a large radius

                g->tgt[i].x = nx;
                g->tgt[i].y = ny;
                g->tgt[i].r = r;
                g->tgt[i].ti = ti;
                g->tgt[i].active = 1;// when =1 target will appear
                g->tgt[i].born = HAL_GetTick();// count the lifetime of targets

                // Random velocity for phase 2
                int8_t spd = (int8_t)(1 + (uint8_t)(Random_U16(3)));
                uint8_t dir = (uint8_t)(Random_U16(4));
                g->tgt[i].vx = (dir==0||dir==1) ? spd : -spd;
                g->tgt[i].vy = (dir==0||dir==2) ? spd : -spd;
                return;
            }
            tries++;
        }
        // if 100 tries fail, place without collision check as last resort
        // This prevents the game hanging if the screen is very full
        {
            int16_t r = T_MIN_R;
            g->tgt[i].x = Rnd_Range(r+2, SCREEN_W-r-2);
            g->tgt[i].y = Rnd_Range(PLAY_TOP+r+2, GUN_Y-r-4);
            g->tgt[i].r = r;
            g->tgt[i].ti = 3;  // yellow, easiest/largest
            g->tgt[i].active = 1;
            g->tgt[i].born = HAL_GetTick();
            g->tgt[i].vx = 1;
            g->tgt[i].vy = 1;
        }
        return;
    }
}

// MOVE CROSSHAIR
static void move(GS *g) 
{
    // Only move if joystick is outside centre (library handles deadzone)
    if(joystick_data.direction == CENTRE) return;

    int16_t dx = 0;
    int16_t dy = 0;

    // teacher's switch - 8 discrete directions, fixed speed
    switch(joystick_data.direction) {
        case N: dy = -JOY_MAX_SPEED; break;
        case NE: dy = -JOY_MAX_SPEED; dx = JOY_MAX_SPEED; break;
        case E: dx = JOY_MAX_SPEED; break;
        case SE: dy = JOY_MAX_SPEED; dx = JOY_MAX_SPEED; break;
        case S: dy = JOY_MAX_SPEED; break;
        case SW: dy = JOY_MAX_SPEED; dx = -JOY_MAX_SPEED; break;
        case W: dx = -JOY_MAX_SPEED; break;
        case NW: dy = -JOY_MAX_SPEED; dx = -JOY_MAX_SPEED; break;
        default: break;
    }

    //int32_t intermediate prevents overflow at boundaries
    int32_t new_x = (int32_t)g->cx + dx; // new x-axis coordinate
    int32_t new_y = (int32_t)g->cy + dy;//  new y-axis coordinate

    // Clamp to play area
    if(new_x < XHAIR_ARM) new_x = XHAIR_ARM;
    if(new_x > SCREEN_W-XHAIR_ARM-1) new_x = SCREEN_W-XHAIR_ARM-1;
    if(new_y < PLAY_TOP+XHAIR_ARM) new_y = PLAY_TOP+XHAIR_ARM;
    if(new_y > PLAY_BOT-XHAIR_ARM) new_y = PLAY_BOT-XHAIR_ARM;

    g->cx = (int16_t)new_x;
    g->cy = (int16_t)new_y;//Ensure that there will be no overflow of the storage location.
}

// UPDATE MOVING TARGETS (after 30s)
static void update_targets(GS *g) 
{
    for(uint8_t i=0;i<MAX_TARGETS;i++){
        if(!g->tgt[i].active) continue;
        erase_tgt(&g->tgt[i]);
        // int32_t intermediate prevents overflow on position update ***
        int32_t nx = (int32_t)g->tgt[i].x + (int32_t)g->tgt[i].vx;
        int32_t ny = (int32_t)g->tgt[i].y + (int32_t)g->tgt[i].vy;
        int16_t r  = g->tgt[i].r;

        // Bounce off walls, fix position before assigning
        //If the target touches the edge of the screen, the reverse speed and position will be applied.
        if(nx - r < 1) { nx = r+1; g->tgt[i].vx = -g->tgt[i].vx; }
        if(nx + r > SCREEN_W-1) { nx = SCREEN_W-1-r; g->tgt[i].vx = -g->tgt[i].vx; } //The left and right boundaries rebound. 
        if(ny - r < PLAY_TOP+1) { ny = PLAY_TOP+r+1; g->tgt[i].vy = -g->tgt[i].vy; }   
        if(ny + r > GUN_Y-2) { ny = GUN_Y-r-2; g->tgt[i].vy = -g->tgt[i].vy; }//The top and botton boundaries rebound.

        g->tgt[i].x = (int16_t)nx;
        g->tgt[i].y = (int16_t)ny;//Ensure that there will be no overflow of the storage location.
    }
}

//check hits
static uint16_t check_hit(GS *g) {
    for(uint8_t i=0;i<MAX_TARGETS;i++){
        if(!g->tgt[i].active) continue;
        // uses Circles_Overlap for consistency and clarity
        if(Circles_Overlap(g->cx, g->cy, 2,
            //when the radius was 1, it's difficult to get scores,so changed to 2, it's much easier
                           g->tgt[i].x, g->tgt[i].y, g->tgt[i].r)){
            uint8_t pts = TT[g->tgt[i].ti].points;
            erase_tgt(&g->tgt[i]);
            g->tgt[i].active = 0;
            //If it hits, erase the target, set the "active" flag to 0 to mark it as dead, and then return the score.
            return pts;
        }
    }                                                                                        
    return 0;//If the gameplay of an FPS game is not smooth, it will be very inaccurate.:(
}

// GUN SELECTION MENU
static uint16_t gun_select_screen(void) {
    uint16_t sel = 0;
    Direction last_dir = CENTRE;

    while(1) {
        LCD_Fill_Buffer(0);
        LCD_printString("SELECT GUN", 55, 10, 1, 2);
        LCD_printString("BT3 Confirm", 55, 215, 13, 1);

        for(uint8_t i=0;i<NUM_GUNS;i++){
            uint16_t gx = 20 + i*74;
            uint16_t gy = 90;

            if(i==sel){
                LCD_Draw_Rect(gx-4, gy-4, GUN_W+8, GUN_H+8, 6, 0);
                LCD_Draw_Rect(gx-3, gy-3, GUN_W+6, GUN_H+6, 6, 0);
            } else {
                LCD_Draw_Rect(gx-4, gy-4, GUN_W+8, GUN_H+8, 13, 0);
            }   //The currently selected gun is highlighted with a double-layered yellow border,
                // while the other guns are displayed with a single-layered gray border.
            LCD_Draw_Sprite(gx, gy, GUN_H, GUN_W, GUNS[i].sprite);

            uint16_t tx = gx;
            if(i == sel){
                LCD_printString((char*)GUNS[i].name, tx, gy+GUN_H+8, 6, 1); 
            } else {
                LCD_printString((char*)GUNS[i].name, tx, gy+GUN_H+8, 13, 1);
            }
            //different guns have different speed of shooting
            if(i==0) LCD_printString("SPD:MED", tx, gy+GUN_H+20, 13, 1);
            if(i==1) LCD_printString("SPD:SLW", tx, gy+GUN_H+20, 13, 1);
            if(i==2) LCD_printString("SPD:FST", tx, gy+GUN_H+20, 13, 1);
        }
        //If there are no arrows indicating opposite directions on the left and right sides, players can switch using the joystick.
        if(sel>0)          LCD_printString("<", 8,   100, 1, 2);
        if(sel<NUM_GUNS-1) LCD_printString(">", 222, 100, 1, 2);

        LCD_Refresh(&cfg0);
        //Wait for 150 milliseconds before reading the input to prevent rapid switching.
        HAL_Delay(150);
        Input_Read();
        Joystick_Read(&joystick_cfg, &joystick_data);
        //Prevent continuous switching in a single direction
        Direction d = joystick_data.direction;
        if(d==E && last_dir!=E && sel<NUM_GUNS-1) sel++;
        if(d==W && last_dir!=W && sel>0)          sel--;
        last_dir = d;//Each frame updates the current direction.

        if(current_input.btn3_pressed) return sel;//lock in, start gaming
        if(current_input.btn2_pressed) return 0;//return to menu
    }
}

// GAME OVER
static void game_over(GS *g) {
    LCD_Fill_Buffer(0);
    LCD_printString("GAME OVER", 35, 50, 2, 3);
    char buf[30];
    snprintf(buf,sizeof(buf),"Score: %d",(int)g->score);
    LCD_printString(buf,55,105,1,2);//final score
    if(g->shots>0){
        int acc=((int)g->hits*100)/(int)g->shots;
        snprintf(buf,sizeof(buf),"Acc:   %d%%",acc);//final accuracy
        LCD_printString(buf,55,130,1,2);
    }
    snprintf(buf,sizeof(buf),"Hits:  %d/%d",g->hits,g->shots);//total shoot times and number of hits on the target
    LCD_printString(buf,55,155,1,2);
    LCD_printString("BT3 Play Again",25,185,6,1);
    LCD_printString("BT2 Main Menu", 30,203,13,1);
    LCD_Refresh(&cfg0);
}

// MAIN ENTRY
MenuState Game2_Run(void) 
{
    LCD_Fill_Buffer(0);
    LCD_printString("CALIBRATING", 42, 95, 1, 2);
    LCD_printString("Release joystick", 18, 122, 13, 1);
    LCD_Refresh(&cfg0);
    HAL_Delay(1500);
    Joystick_Calibrate(&joystick_cfg);  // auto-finds true centre point

    LCD_Fill_Buffer(0);
    LCD_printString("READY!", 72, 108, 3, 2);
    LCD_Refresh(&cfg0);
    HAL_Delay(500);  //calibration completed

    // Gun selection
    uint8_t gun_idx = gun_select_screen();

    // Initialise game state, all "0"
    GS g;
    g.cx = SCREEN_W/2;
    g.cy = SCREEN_H/2 - 20;
    g.score   = 0;
    g.hits    = 0;
    g.shots   = 0;
    g.t_start     = HAL_GetTick();
    g.t_spawn     = HAL_GetTick();
    g.t_last_shot = 0;
    g.spawn_ms    = 1200;
    g.recoil      = 0;
    g.gun_idx     = gun_idx;
    g.warned      = 0;
    for(uint8_t i=0;i<MAX_TARGETS;i++) g.tgt[i].active=0;

    // Initial draw
    LCD_Fill_Buffer(0);
    spawn(&g);
    hud(&g);
    for(uint8_t i=0;i<MAX_TARGETS;i++) if(g.tgt[i].active) draw_tgt(&g.tgt[i]);
    draw_gun(&g);
    xhair(g.cx,g.cy,1);
    LCD_Refresh(&cfg0);

    //MAIN LOOP
    //record the start time of each frame
    while(1){
        uint32_t t0 = HAL_GetTick();
        //The button and joystick data are at the very top of the logic hierarchy, and all functions are based on these two sets.
        Input_Read();
        Joystick_Read(&joystick_cfg, &joystick_data);
        //at any time, pressing BT2 will immediately return you to the main menu, with the highest priority.
        if(current_input.btn2_pressed) return MENU_STATE_HOME;

        // Time elapsed — subtraction handles uint32_t overflow correctly
        uint32_t el = HAL_GetTick() - g.t_start;
        if(el >= GAME_MS){
            game_over(&g);
            while(1){
                Input_Read();
                if(current_input.btn3_pressed) return Game2_Run();//Make a recursive call to itself and start the game again.
                if(current_input.btn2_pressed) return MENU_STATE_HOME;//return to main menu
                HAL_Delay(50);
            }
        }

        int16_t ox = g.cx, oy = g.cy;
        int16_t  orc = g.recoil;
        move(&g);

        // Shoot with cooldown
        uint32_t cd = GUNS[g.gun_idx].cooldown_ms;
        if(current_input.btn3_pressed && (HAL_GetTick()-g.t_last_shot) >= cd){
            // shots overflow protection 
            if(g.shots < SHOTS_MAX) g.shots++;
            g.t_last_shot = HAL_GetTick();
            uint16_t pts = check_hit(&g);
            if(pts > 0)
            {
                // hits and score overflow protection
                if(g.hits < HITS_MAX) g.hits++;
                if(g.score < SCORE_MAX) g.score = (int16_t)(g.score + pts);
                buzzer_tone(&buzzer_cfg, NOTE_C6, 70);
                HAL_Delay(40);
                buzzer_off(&buzzer_cfg);
            } else {
                buzzer_tone(&buzzer_cfg, NOTE_C4, 40);
                HAL_Delay(30);
                buzzer_off(&buzzer_cfg);
            }
            g.recoil = -RECOIL_PX;
        }
        //The recoil force rebounds by 1 pixel for each frame until it returns to 0.
        if(g.recoil < 0) g.recoil++;

        // Phase 2: targets start moving after 30s
        uint8_t moving = (el >= MOVE_START_MS);
        if(moving && !g.warned){
            g.warned = 1;
            LCD_Fill_Buffer(0);
            LCD_printString("TARGETS", 55, 90,  2, 3);
            LCD_printString("MOVING!", 55, 125, 2, 3);
            LCD_Refresh(&cfg0);
            buzzer_tone(&buzzer_cfg, NOTE_A5, 80);
            HAL_Delay(200); buzzer_off(&buzzer_cfg);
            HAL_Delay(200);
            buzzer_tone(&buzzer_cfg, NOTE_A5, 80);
            HAL_Delay(200); buzzer_off(&buzzer_cfg);
            HAL_Delay(200);
            LCD_Fill_Buffer(0);
            for(uint16_t i=0;i<MAX_TARGETS;i++) if(g.tgt[i].active) draw_tgt(&g.tgt[i]);
            draw_gun(&g);
            xhair(g.cx,g.cy,1);
            hud(&g);
            LCD_Refresh(&cfg0);
        }

        if(moving) update_targets(&g);

        // Expire targets
        uint32_t lifetime = moving ? (T_LIFETIME_MS*2) : T_LIFETIME_MS;//moving targets have more time for aiming
        for(uint8_t i=0;i<MAX_TARGETS;i++){
            if(!g.tgt[i].active) continue;
            if((HAL_GetTick()-g.tgt[i].born) >= lifetime){
                erase_tgt(&g.tgt[i]);
                g.tgt[i].active = 0;//Marked as 0 indicates that the target was not hit.
            }
        }

        // Spawn ramp — difficulty increases every 5 seconds
        uint32_t ramp = el/5000;
        g.spawn_ms = (ramp*150 < 700) ? (1200-ramp*150) : 500;
        if((HAL_GetTick()-g.t_spawn) >= g.spawn_ms){
            spawn(&g);
            g.t_spawn = HAL_GetTick();
        }

        // Make sure that the sequence is to erase first and then draw the new one.
        xhair(ox, oy, 0);
        if(orc != g.recoil) erase_gun(&g, orc);
        for(uint8_t i=0;i<MAX_TARGETS;i++) if(g.tgt[i].active) draw_tgt(&g.tgt[i]);
        draw_gun(&g);
        xhair(g.cx, g.cy, 1);
        hud(&g);
        LCD_Refresh(&cfg0);

        // Frame rate cap
        uint32_t ft = HAL_GetTick() - t0;
        if(ft < FRAME_MS) HAL_Delay(FRAME_MS - ft);
    }
}