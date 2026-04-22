#ifndef HEADER_H
#define HEADER_H

#include <SDL2/SDL.h>
#include <stdio.h>
#include <SDL2/SDL_image.h>
#define WINDOW_WIDTH 1280
#define WINDOW_HEIGHT 720

#define PLAYER_SPEED 6.0f
#define JUMP_FORCE -14.0f
#define GRAVITY 0.7f
#define ATTACK_DURATION 12
#define ATTACK_RANGE 35
#define NPC_COLS 9
#define NPC_ROWS 6
#define WALK_COLS 9
#define WALK_ROWS 2
#define WALK_RIGHT_ROW 1
#define SLASH_COLS 6
#define SLASH_ROWS 2
#define DIE_COLS 6
#define DIE_ROWS 1
#define ENEMY_HEALTH_MAX 3
#define ENEMY_ALIVE 0
#define ENEMY_INJURED 1
#define ENEMY_NEUTRALIZED 2
#define ENEMY_ATTACKING 3
#define ENEMY_ATTACK_RANGE 45
#define ENEMY_ATTACK_DURATION 24
#define ENEMY_ATTACK_COOLDOWN 55
#define PLAYER_HIT_SCORE 10
#define PLAYER_DAMAGE_SCORE 10

typedef struct
{
    float x;
    float y;
    float vx;
    float vy;
    int w;
    int h;
    int onGround;
    int facingRight;
    int attacking;
    int attackTimer;
    int score;
} Player;

typedef struct
{
    int groundY;
} World;

typedef struct
{
    float x;
    float y;
    int w;
    int h;
    SDL_Texture *walkTexture;
    SDL_Texture *slashTexture;
    SDL_Texture *dieTexture;
    SDL_Rect srcRect;
    SDL_Rect dstRect;
    int useSprite;
    int direction;
    int posMin;
    int posMax;
    int action;
    int health;
    int maxHealth;
    int state;
    int attackTimer;
    int attackCooldown;
} NPC;
int initSDL(SDL_Window **window, SDL_Renderer **renderer);
void shutdownSDL(SDL_Window *window, SDL_Renderer *renderer);
void initNPC(NPC *npc, SDL_Renderer *renderer);
void destroyNPC(NPC *npc);
void handlePlayerInput(Player *player, const Uint8 *keystate);
void updatePlayer(Player *player, World *world);
void updateNPC(NPC *npc);
void renderNPC(SDL_Renderer *renderer, NPC *npc);
void renderScene(SDL_Renderer *renderer, Player *player, World *world, NPC npcs[], int npcCount);
int checkBoundingBoxCollision(SDL_Rect a, SDL_Rect b);

#endif
