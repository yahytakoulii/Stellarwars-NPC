#include "header.h"

int main(int argc, char *argv[])
{
    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    SDL_Event event;
    int running = 1;
    int lastCollision[2] = {0, 0};
    char title[128];

    Player player = {100, 560, 0, 0, 50, 60, 1, 1, 0, 0, 0};
    World world = {620};
    NPC npcs[2] = {
        {500, 492, 128, 128, NULL, NULL, NULL, {0, 0, 0, 0}, {500, 492, 128, 128}, 0, 0, 420, 620, 0, 0, 0, 0, 0, 0},
        {850, 492, 128, 128, NULL, NULL, NULL, {0, 0, 0, 0}, {850, 492, 128, 128}, 0, 0, 770, 970, 0, 0, 0, 0, 0, 0}
    };

    (void)argc;
    (void)argv;

    if (!initSDL(&window, &renderer))
        return 1;

    initNPC(&npcs[0], renderer);
    initNPC(&npcs[1], renderer);

    while (running)
    {
        int continuer = 1;
        int i;
        const Uint8 *keystate;
        SDL_Rect playerRect;
        SDL_Rect attackRect;

        snprintf(title, sizeof(title), "NPC Initialization Test - Score: %d", player.score);
        SDL_SetWindowTitle(window, title);
        renderScene(renderer, &player, &world, npcs, 2);

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
                continuer = 0;
        }

        running = continuer;
        if (!running)
            continue;

        keystate = SDL_GetKeyboardState(NULL);
        handlePlayerInput(&player, keystate);
        updatePlayer(&player, &world);

        playerRect.x = (int)player.x;
        playerRect.y = (int)player.y;
        playerRect.w = player.w;
        playerRect.h = player.h;

        attackRect.y = (int)player.y + 10;
        attackRect.w = ATTACK_RANGE;
        attackRect.h = player.h - 20;

        if (player.facingRight)
            attackRect.x = (int)player.x + player.w;
        else
            attackRect.x = (int)player.x - ATTACK_RANGE;

        for (i = 0; i < 2; i++)
        {
            int collision = 0;

            if (player.attacking)
                collision = checkBoundingBoxCollision(attackRect, npcs[i].dstRect);

            if (collision && !lastCollision[i] && npcs[i].health > 0)
            {
                player.score += PLAYER_HIT_SCORE;
                npcs[i].health--;

                if (npcs[i].health <= 0)
                {
                    npcs[i].health = 0;
                    npcs[i].state = ENEMY_NEUTRALIZED;
                    npcs[i].action = 0;
                }
                else
                    npcs[i].state = ENEMY_INJURED;
            }

            if (npcs[i].state != ENEMY_NEUTRALIZED && npcs[i].attackCooldown <= 0)
            {
                SDL_Rect enemyAttackRect;

                enemyAttackRect.y = npcs[i].dstRect.y + 18;
                enemyAttackRect.w = npcs[i].dstRect.w + ENEMY_ATTACK_RANGE;
                enemyAttackRect.h = npcs[i].dstRect.h - 36;

                if (npcs[i].direction == 0)
                    enemyAttackRect.x = npcs[i].dstRect.x;
                else
                    enemyAttackRect.x = npcs[i].dstRect.x - ENEMY_ATTACK_RANGE;

                if (checkBoundingBoxCollision(enemyAttackRect, playerRect))
                {
                    npcs[i].state = ENEMY_ATTACKING;
                    npcs[i].attackTimer = ENEMY_ATTACK_DURATION;
                    npcs[i].attackCooldown = ENEMY_ATTACK_COOLDOWN;
                    npcs[i].action = 0;
                    player.score -= PLAYER_DAMAGE_SCORE;
                }
            }

            if (player.attacking)
                lastCollision[i] = collision;
            else
                lastCollision[i] = 0;
        }

        updateNPC(&npcs[0]);
        updateNPC(&npcs[1]);
    }
    destroyNPC(&npcs[0]);
    destroyNPC(&npcs[1]);
    shutdownSDL(window, renderer);

    return 0;
}
