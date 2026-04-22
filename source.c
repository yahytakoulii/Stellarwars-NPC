#include "header.h"

int checkBoundingBoxCollision(SDL_Rect a, SDL_Rect b)
{
    if ((a.x + a.w < b.x) ||
        (a.x > b.x + b.w) ||
        (a.y + a.h < b.y) ||
        (a.y > b.y + b.h))
        return 0;

    return 1;
}

static void setNPCWalkFrame(NPC *npc)
{
    if (npc->walkTexture)
    {
        int textureW;
        int textureH;

        SDL_QueryTexture(npc->walkTexture, NULL, NULL, &textureW, &textureH);
        npc->srcRect.w = textureW / WALK_COLS;
        npc->srcRect.h = textureH / WALK_ROWS;
    }
    else
    {
        npc->srcRect.w = npc->w;
        npc->srcRect.h = npc->h;
    }

    npc->srcRect.x = 0;
    npc->srcRect.y = WALK_RIGHT_ROW * npc->srcRect.h;
}

static SDL_Rect getGroundedDrawRect(NPC *npc, int w, int h)
{
    SDL_Rect drawRect;

    drawRect.x = npc->dstRect.x;
    drawRect.y = npc->dstRect.y + npc->dstRect.h - h;
    drawRect.w = w;
    drawRect.h = h;
    return drawRect;
}

int initSDL(SDL_Window **window, SDL_Renderer **renderer)
{
    int imgFlags = IMG_INIT_PNG;

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        printf("SDL init error: %s\n", SDL_GetError());
        return 0;
    }

    if ((IMG_Init(imgFlags) & imgFlags) != imgFlags)
    {
        printf("SDL_image init error: %s\n", IMG_GetError());
        SDL_Quit();
        return 0;
    }

    *window = SDL_CreateWindow(
        "NPC Initialization Test",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        0
    );

    if (!*window)
    {
        printf("Window error: %s\n", SDL_GetError());
        SDL_Quit();
        return 0;
    }

    *renderer = SDL_CreateRenderer(*window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    if (!*renderer)
        *renderer = SDL_CreateRenderer(*window, -1, SDL_RENDERER_SOFTWARE);

    if (!*renderer)
    {
        printf("Renderer error: %s\n", SDL_GetError());
        SDL_DestroyWindow(*window);
        IMG_Quit();
        SDL_Quit();
        return 0;
    }

    return 1;
}

void shutdownSDL(SDL_Window *window, SDL_Renderer *renderer)
{
    if (renderer)
        SDL_DestroyRenderer(renderer);

    if (window)
        SDL_DestroyWindow(window);

    IMG_Quit();
    SDL_Quit();
}

void initNPC(NPC *npc, SDL_Renderer *renderer)
{
    SDL_Surface *surface;
    SDL_Texture *walkTexture = NULL;
    SDL_Texture *slashTexture = NULL;
    SDL_Texture *dieTexture = NULL;
    int useSprite = 0;
    int srcW = npc->w;
    int srcH = npc->h;

    surface = IMG_Load("walk.png");
    if (surface)
    {
        walkTexture = SDL_CreateTextureFromSurface(renderer, surface);
        srcW = surface->w / WALK_COLS;
        srcH = surface->h / WALK_ROWS;
        useSprite = 1;
        SDL_FreeSurface(surface);
    }

    surface = IMG_Load("slash.png");
    if (surface)
    {
        slashTexture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
    }

    surface = IMG_Load("die.png");
    if (surface)
    {
        dieTexture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_FreeSurface(surface);
    }

    *npc = (NPC){
        npc->x,
        npc->y,
        npc->w,
        npc->h,
        walkTexture,
        slashTexture,
        dieTexture,
        {0, 0, srcW, srcH},
        {(int)npc->x, (int)npc->y, npc->w, npc->h},
        useSprite,
        0,
        npc->posMin,
        npc->posMax,
        0,
        ENEMY_HEALTH_MAX,
        ENEMY_HEALTH_MAX,
        ENEMY_ALIVE,
        0,
        0
    };
}

void destroyNPC(NPC *npc)
{
    if (npc->walkTexture)
        SDL_DestroyTexture(npc->walkTexture);

    if (npc->slashTexture)
        SDL_DestroyTexture(npc->slashTexture);

    if (npc->dieTexture)
        SDL_DestroyTexture(npc->dieTexture);

    npc->walkTexture = NULL;
    npc->slashTexture = NULL;
    npc->dieTexture = NULL;
}

void handlePlayerInput(Player *player, const Uint8 *keystate)
{
    player->vx = 0;

    if (keystate[SDL_SCANCODE_Q] || keystate[SDL_SCANCODE_A] || keystate[SDL_SCANCODE_LEFT])
    {
        player->vx = -PLAYER_SPEED;
        player->facingRight = 0;
    }
    if (keystate[SDL_SCANCODE_D] || keystate[SDL_SCANCODE_RIGHT])
    {
        player->vx = PLAYER_SPEED;
        player->facingRight = 1;
    }

    if (keystate[SDL_SCANCODE_Z] && player->onGround)
    {
        player->vy = JUMP_FORCE;
        player->onGround = 0;
    }

    if ((keystate[SDL_SCANCODE_X] || keystate[SDL_SCANCODE_SPACE]) && !player->attacking)
    {
        player->attacking = 1;
        player->attackTimer = ATTACK_DURATION;
    }
}

void updatePlayer(Player *player, World *world)
{
    player->x += player->vx;
    player->vy += GRAVITY;
    player->y += player->vy;

    if (player->x < 0)
        player->x = 0;
    if (player->x + player->w > WINDOW_WIDTH)
        player->x = WINDOW_WIDTH - player->w;

    if (player->y + player->h >= world->groundY)
    {
        player->y = world->groundY - player->h;
        player->vy = 0;
        player->onGround = 1;
    }

    if (player->attacking)
    {
        player->attackTimer--;

        if (player->attackTimer <= 0)
        {
            player->attacking = 0;
            player->attackTimer = 0;
        }
    }
}

void updateNPC(NPC *npc)
{
    if (npc->attackCooldown > 0)
        npc->attackCooldown--;

    if (npc->state == ENEMY_NEUTRALIZED)
    {
        if (npc->dieTexture)
        {
            int dieW;
            int dieH;
            int dieFrameW;

            SDL_QueryTexture(npc->dieTexture, NULL, NULL, &dieW, &dieH);
            dieFrameW = dieW / DIE_COLS;

            npc->srcRect.y = 0;
            npc->srcRect.w = dieFrameW;
            npc->srcRect.h = dieH / DIE_ROWS;

            if (npc->action < DIE_COLS * 8)
            {
                npc->srcRect.x = (npc->action / 8) * dieFrameW;
                npc->action++;
            }
            else
            {
                npc->dstRect.w = 0;
                npc->dstRect.h = 0;
                return;
            }
        }

        npc->dstRect.x = (int)npc->x;
        npc->dstRect.y = (int)npc->y;
        npc->dstRect.w = npc->w;
        npc->dstRect.h = npc->h;
        return;
    }

    if (npc->state == ENEMY_ATTACKING)
    {
        if (npc->slashTexture)
        {
            int slashW;
            int slashH;
            int slashFrameW;
            int slashFrameH;
            int frame;

            SDL_QueryTexture(npc->slashTexture, NULL, NULL, &slashW, &slashH);
            slashFrameW = slashW / SLASH_COLS;
            slashFrameH = slashH / SLASH_ROWS;
            frame = (ENEMY_ATTACK_DURATION - npc->attackTimer) / 4;

            if (frame >= SLASH_COLS)
                frame = SLASH_COLS - 1;

            npc->srcRect.x = frame * slashFrameW;
            npc->srcRect.y = (npc->direction == 0) ? slashFrameH : 0;
            npc->srcRect.w = slashFrameW;
            npc->srcRect.h = slashFrameH;
        }

        npc->attackTimer--;
        if (npc->attackTimer <= 0)
        {
            npc->attackTimer = 0;
            if (npc->health < npc->maxHealth)
                npc->state = ENEMY_INJURED;
            else
                npc->state = ENEMY_ALIVE;
            npc->action = 0;
            setNPCWalkFrame(npc);
        }

        npc->dstRect.x = (int)npc->x;
        npc->dstRect.y = (int)npc->y;
        npc->dstRect.w = npc->w;
        npc->dstRect.h = npc->h;
        return;
    }

    if ((int)npc->x > npc->posMax)
        npc->direction = 1;

    if ((int)npc->x < npc->posMin)
        npc->direction = 0;

    if (npc->direction == 0)
        npc->x++;
    else
        npc->x--;

    if (npc->useSprite)
    {
        if (npc->srcRect.w > npc->w)
            setNPCWalkFrame(npc);

        npc->srcRect.y = WALK_RIGHT_ROW * npc->srcRect.h;

        if (npc->srcRect.x == (WALK_COLS - 1) * npc->srcRect.w)
            npc->srcRect.x = 0;
        else
            npc->srcRect.x += npc->srcRect.w;
    }

    npc->dstRect.x = (int)npc->x;
    npc->dstRect.y = (int)npc->y;
    npc->dstRect.w = npc->w;
    npc->dstRect.h = npc->h;
}

void renderNPC(SDL_Renderer *renderer, NPC *npc)
{
    SDL_Rect healthBarBg = {npc->dstRect.x, npc->dstRect.y - 12, npc->dstRect.w, 8};
    SDL_Rect healthBar = healthBarBg;

    if (npc->state == ENEMY_NEUTRALIZED && npc->action >= DIE_COLS * 8)
        return;

    if (npc->maxHealth > 0)
        healthBar.w = (npc->dstRect.w * npc->health) / npc->maxHealth;

    if (npc->state == ENEMY_NEUTRALIZED && npc->dieTexture)
    {
        SDL_Rect dieDst = getGroundedDrawRect(npc, npc->w, npc->h);

        SDL_RenderCopy(renderer, npc->dieTexture, &npc->srcRect, &dieDst);
    }
    else if (npc->state == ENEMY_ATTACKING && npc->slashTexture)
    {
        SDL_Rect slashDst = getGroundedDrawRect(npc, npc->w + ENEMY_ATTACK_RANGE, npc->h);

        if (npc->direction != 0)
            slashDst.x -= ENEMY_ATTACK_RANGE;

        SDL_RenderCopy(renderer, npc->slashTexture, &npc->srcRect, &slashDst);
    }
    else if (npc->useSprite && npc->walkTexture)
    {
        SDL_Rect walkDst = getGroundedDrawRect(npc, npc->w, npc->h);
        SDL_RendererFlip flip = SDL_FLIP_NONE;

        if (npc->direction != 0)
            flip = SDL_FLIP_HORIZONTAL;

        SDL_RenderCopyEx(renderer, npc->walkTexture, &npc->srcRect, &walkDst, 0, NULL, flip);
    }
    else
    {
        SDL_SetRenderDrawColor(renderer, 140, 140, 140, 255);
        SDL_RenderFillRect(renderer, &npc->dstRect);
    }

    SDL_SetRenderDrawColor(renderer, 60, 60, 60, 255);
    SDL_RenderFillRect(renderer, &healthBarBg);

    if (npc->state == ENEMY_ALIVE)
        SDL_SetRenderDrawColor(renderer, 40, 180, 40, 255);
    else if (npc->state == ENEMY_INJURED)
        SDL_SetRenderDrawColor(renderer, 200, 180, 40, 255);
    else if (npc->state == ENEMY_ATTACKING)
        SDL_SetRenderDrawColor(renderer, 210, 70, 40, 255);
    else
        SDL_SetRenderDrawColor(renderer, 170, 40, 40, 255);

    SDL_RenderFillRect(renderer, &healthBar);
}

void renderScene(SDL_Renderer *renderer, Player *player, World *world, NPC npcs[], int npcCount)
{
    int i;
    SDL_Rect playerRect = {(int)player->x, (int)player->y, player->w, player->h};
    SDL_Rect attackRect;
    SDL_Rect hill = {180, 430, 320, 190};
    SDL_Rect ground = {0, world->groundY, WINDOW_WIDTH, WINDOW_HEIGHT - world->groundY};

    SDL_SetRenderDrawColor(renderer, 135, 206, 235, 255);
    SDL_RenderClear(renderer);

    SDL_SetRenderDrawColor(renderer, 100, 180, 100, 255);
    SDL_RenderFillRect(renderer, &hill);

    SDL_SetRenderDrawColor(renderer, 70, 140, 70, 255);
    SDL_RenderFillRect(renderer, &ground);

    SDL_SetRenderDrawColor(renderer, 200, 60, 60, 255);
    SDL_RenderFillRect(renderer, &playerRect);

    if (player->attacking)
    {
        attackRect.y = playerRect.y + 10;
        attackRect.w = ATTACK_RANGE;
        attackRect.h = playerRect.h - 20;

        if (player->facingRight)
            attackRect.x = playerRect.x + playerRect.w;
        else
            attackRect.x = playerRect.x - ATTACK_RANGE;

        SDL_SetRenderDrawColor(renderer, 255, 220, 60, 255);
        SDL_RenderFillRect(renderer, &attackRect);
    }

    for (i = 0; i < npcCount; i++)
        renderNPC(renderer, &npcs[i]);

    SDL_RenderPresent(renderer);
}
