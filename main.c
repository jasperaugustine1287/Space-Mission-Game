/*
 * STARBOUND: ORBITAL RESCUE
 */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define SCREEN_W 1280
#define SCREEN_H 720
#define MAX_ENTITIES 80
#define MAX_STARS 180
#define MAX_PARTICLES 180
#define PI 3.14159265358979323846f

typedef struct { float x, y, speed, size, twinkle; int layer; } Star;
typedef struct { float x, y, vx, vy, life, maxLife, size; SDL_Color color; bool active; } Particle;
typedef struct { SDL_Texture *texture; int w, h; } Texture;
typedef struct { float x, y, vx, vy; float fuel; int health; float invulnerability; float shieldTime, shieldCooldown; float tilt; } Spacecraft;

typedef enum { ENT_ASTEROID, ENT_STAR, ENT_FUEL, ENT_CORE, ENT_PORTAL, ENT_DRONE } EntityType;
typedef struct { EntityType type; float x, y, vx, vy, size, angle, spin, phase; bool active; } Entity;
typedef enum { MODE_MISSION, MODE_ENDLESS } GameMode;
typedef enum { STATE_MENU, STATE_NAME_ENTRY, STATE_PLAYING, STATE_PAUSED, STATE_STAGE_CLEAR, STATE_GAME_OVER, STATE_WIN } GameState;
typedef struct {
    GameState state;
    GameMode mode;
    int menuChoice;
    char playerName[32];
    size_t leaderboardOffset;
    bool scoreRecorded;
    Spacecraft ship;
    Entity entities[MAX_ENTITIES];
    Star stars[MAX_STARS];
    Particle particles[MAX_PARTICLES];
    int stage, cores, coreGoal, score;
    float asteroidTimer, pickupTimer, droneTimer, stageClearTimer, elapsed;
    bool portalSpawned;
    bool running;
} Game;

typedef struct { char name[32]; int score; char mode[16]; } ScoreEntry;

typedef struct { char ch; const char *rows[7]; } Glyph;

static SDL_Window *gWindow = NULL;
static SDL_Renderer *gRenderer = NULL;
static Texture gBackground = {0}, gShip = {0}, gAsteroid = {0}, gStar = {0}, gFuel = {0}, gCrystal = {0}, gOrb = {0}, gPortal = {0}, gDrone = {0};
static Game g;
static ScoreEntry *gLeaderboard = NULL;
static size_t gLeaderboardCount = 0;
#define LEADERBOARD_VISIBLE 10

static const Glyph FONT[] = {
 {'A',{"01110","10001","10001","11111","10001","10001","10001"}},
 {'B',{"11110","10001","10001","11110","10001","10001","11110"}},
 {'C',{"01111","10000","10000","10000","10000","10000","01111"}},
 {'D',{"11110","10001","10001","10001","10001","10001","11110"}},
 {'E',{"11111","10000","10000","11110","10000","10000","11111"}},
 {'F',{"11111","10000","10000","11110","10000","10000","10000"}},
 {'G',{"01111","10000","10000","10111","10001","10001","01111"}},
 {'H',{"10001","10001","10001","11111","10001","10001","10001"}},
 {'I',{"11111","00100","00100","00100","00100","00100","11111"}},
 {'J',{"00111","00010","00010","00010","10010","10010","01100"}},
 {'K',{"10001","10010","10100","11000","10100","10010","10001"}},
 {'L',{"10000","10000","10000","10000","10000","10000","11111"}},
 {'M',{"10001","11011","10101","10101","10001","10001","10001"}},
 {'N',{"10001","11001","11001","10101","10011","10011","10001"}},
 {'O',{"01110","10001","10001","10001","10001","10001","01110"}},
 {'P',{"11110","10001","10001","11110","10000","10000","10000"}},
 {'Q',{"01110","10001","10001","10001","10101","10010","01101"}},
 {'R',{"11110","10001","10001","11110","10100","10010","10001"}},
 {'S',{"01111","10000","10000","01110","00001","00001","11110"}},
 {'T',{"11111","00100","00100","00100","00100","00100","00100"}},
 {'U',{"10001","10001","10001","10001","10001","10001","01110"}},
 {'V',{"10001","10001","10001","10001","10001","01010","00100"}},
 {'W',{"10001","10001","10001","10101","10101","10101","01010"}},
 {'X',{"10001","10001","01010","00100","01010","10001","10001"}},
 {'Y',{"10001","10001","01010","00100","00100","00100","00100"}},
 {'Z',{"11111","00001","00010","00100","01000","10000","11111"}},
 {'0',{"01110","10001","10011","10101","11001","10001","01110"}},
 {'1',{"00100","01100","00100","00100","00100","00100","01110"}},
 {'2',{"01110","10001","00001","00010","00100","01000","11111"}},
 {'3',{"11110","00001","00001","01110","00001","00001","11110"}},
 {'4',{"00010","00110","01010","10010","11111","00010","00010"}},
 {'5',{"11111","10000","10000","11110","00001","00001","11110"}},
 {'6',{"01110","10000","10000","11110","10001","10001","01110"}},
 {'7',{"11111","00001","00010","00100","01000","01000","01000"}},
 {'8',{"01110","10001","10001","01110","10001","10001","01110"}},
 {'9',{"01110","10001","10001","01111","00001","00001","01110"}},
 {':',{"00000","00100","00100","00000","00100","00100","00000"}},
 {'.',{"00000","00000","00000","00000","00000","00110","00110"}},
 {',',{"00000","00000","00000","00000","00110","00110","00100"}},
 {'!',{"00100","00100","00100","00100","00100","00000","00100"}},
 {'?',{"01110","10001","00001","00010","00100","00000","00100"}},
 {'-',{"00000","00000","00000","11111","00000","00000","00000"}},
 {'+',{"00000","00100","00100","11111","00100","00100","00000"}},
 {'/',{"00001","00010","00010","00100","01000","01000","10000"}},
 {'%',{"11001","11010","00010","00100","01000","01011","10011"}},
 {'(',{"00010","00100","01000","01000","01000","00100","00010"}},
 {')',{"01000","00100","00010","00010","00010","00100","01000"}},
 {'=',{"00000","11111","00000","11111","00000","00000","00000"}},
 {'<',{"00010","00100","01000","10000","01000","00100","00010"}},
 {'>',{"01000","00100","00010","00001","00010","00100","01000"}},
 {'_',{"00000","00000","00000","00000","00000","00000","11111"}},
 {'\'',{"00100","00100","00000","00000","00000","00000","00000"}},
 {'"',{"01010","01010","00000","00000","00000","00000","00000"}},
 {'[',{"01110","01000","01000","01000","01000","01000","01110"}},
 {']',{"01110","00010","00010","00010","00010","00010","01110"}},
 {'|',{"00100","00100","00100","00100","00100","00100","00100"}},
};

static float randf(float min, float max) { return min + (float)rand() / (float)RAND_MAX * (max - min); }
static int randi(int min, int max) { return min + rand() % (max - min + 1); }
static SDL_Color rgba(Uint8 r, Uint8 g, Uint8 b, Uint8 a) { SDL_Color c = {r,g,b,a}; return c; }
static void color(SDL_Color c) { SDL_SetRenderDrawColor(gRenderer, c.r, c.g, c.b, c.a); }
static void fillRect(int x, int y, int w, int h, SDL_Color c) { SDL_FRect r = {(float)x,(float)y,(float)w,(float)h}; color(c); SDL_RenderFillRect(gRenderer, &r); }
static void strokeRect(int x, int y, int w, int h, SDL_Color c) { SDL_FRect r = {(float)x,(float)y,(float)w,(float)h}; color(c); SDL_RenderRect(gRenderer, &r); }
static void line(int x1, int y1, int x2, int y2, SDL_Color c) { color(c); SDL_RenderLine(gRenderer,(float)x1,(float)y1,(float)x2,(float)y2); }

static const Glyph *findGlyph(char ch) {
    ch = (char)toupper((unsigned char)ch);
    for (size_t i = 0; i < sizeof(FONT)/sizeof(FONT[0]); ++i) if (FONT[i].ch == ch) return &FONT[i];
    return NULL;
}
static int textWidth(const char *s, int scale) { int n = (int)strlen(s); return n ? n * 6 * scale - scale : 0; }
static void drawText(const char *s, int x, int y, int scale, SDL_Color c) {
    int ox = x;
    color(c);
    for (; *s; ++s) {
        if (*s == ' ') { x += 4 * scale; continue; }
        const Glyph *gph = findGlyph(*s);
        if (gph) {
            for (int row = 0; row < 7; ++row) {
                const char *bits = gph->rows[row];
                for (int col = 0; col < 5; ++col) if (bits[col] == '1') {
                    SDL_FRect px = {(float)(x + col*scale), (float)(y + row*scale), (float)scale, (float)scale};
                    SDL_RenderFillRect(gRenderer, &px);
                }
            }
        }
        x += 6 * scale;
    }
    (void)ox;
}
static void drawTextShadow(const char *s, int x, int y, int scale, SDL_Color c) {
    drawText(s, x+2, y+2, scale, rgba(0,0,0,150));
    drawText(s, x, y, scale, c);
}
static void centeredText(const char *s, int cx, int y, int scale, SDL_Color c) { drawTextShadow(s, cx - textWidth(s,scale)/2, y, scale, c); }

static void drawCircle(int cx, int cy, int radius, SDL_Color c) {
    color(c);
    int x = radius - 1, y = 0, dx = 1, dy = 1, err = dx - (radius << 1);
    while (x >= y) {
        SDL_RenderPoint(gRenderer, (float)(cx+x), (float)(cy+y)); SDL_RenderPoint(gRenderer, (float)(cx+y), (float)(cy+x));
        SDL_RenderPoint(gRenderer, (float)(cx-y), (float)(cy+x)); SDL_RenderPoint(gRenderer, (float)(cx-x), (float)(cy+y));
        SDL_RenderPoint(gRenderer, (float)(cx-x), (float)(cy-y)); SDL_RenderPoint(gRenderer, (float)(cx-y), (float)(cy-x));
        SDL_RenderPoint(gRenderer, (float)(cx+y), (float)(cy-x)); SDL_RenderPoint(gRenderer, (float)(cx+x), (float)(cy-y));
        if (err <= 0) { ++y; err += dy; dy += 2; }
        if (err > 0) { --x; dx += 2; err += dx - (radius << 1); }
    }
}
static void fillCircle(int cx, int cy, int radius, SDL_Color c) {
    color(c);
    for (int y = -radius; y <= radius; ++y) {
        int span = (int)sqrtf((float)(radius*radius - y*y));
        SDL_RenderLine(gRenderer, (float)(cx-span), (float)(cy+y), (float)(cx+span), (float)(cy+y));
    }
}
static void panel(int x, int y, int w, int h, SDL_Color edge) {
    fillRect(x, y, w, h, rgba(4, 10, 29, 218));
    fillRect(x+2, y+2, w-4, 2, rgba(255,255,255,13));
    strokeRect(x, y, w, h, edge);
    strokeRect(x+4, y+4, w-8, h-8, rgba(edge.r,edge.g,edge.b,55));
    line(x+12,y+h-10,x+36,y+h-10,edge);
    line(x+w-36,y+10,x+w-12,y+10,edge);
}
static void bar(int x, int y, int w, int h, float fraction, SDL_Color mainColor) {
    fillRect(x,y,w,h,rgba(10,18,39,235));
    strokeRect(x,y,w,h,rgba(105,150,207,155));
    int inner=(int)((w-4)*fmaxf(0.0f,fminf(1.0f,fraction)));
    if (inner>0) {
        fillRect(x+2,y+2,inner,h-4,rgba(mainColor.r,mainColor.g,mainColor.b,230));
        fillRect(x+2,y+2,inner,2,rgba(255,255,255,120));
    }
}

static bool loadTexture(Texture *out, const char *path) {
    SDL_Surface *surface = IMG_Load(path);
    if (!surface) { fprintf(stderr, "Could not load %s: %s\n", path, SDL_GetError()); return false; }
    out->texture = SDL_CreateTextureFromSurface(gRenderer, surface);
    out->w = surface->w; out->h = surface->h;
    SDL_DestroySurface(surface);
    if (!out->texture) { fprintf(stderr, "Could not create texture for %s: %s\n", path, SDL_GetError()); return false; }
    SDL_SetTextureBlendMode(out->texture, SDL_BLENDMODE_BLEND);
    return true;
}
static void drawTexture(Texture *t, float x, float y, float w, float h, double angle) {
    if (!t->texture) return;
    SDL_FRect dst = {x-w/2.0f, y-h/2.0f, w, h};
    SDL_RenderTextureRotated(gRenderer,t->texture,NULL,&dst,angle,NULL,SDL_FLIP_NONE);
}
static void destroyTexture(Texture *t) { if(t->texture) SDL_DestroyTexture(t->texture); t->texture=NULL; }

static void initStars(Game *game) {
    for (int i=0;i<MAX_STARS;i++) {
        game->stars[i].x=randf(0,SCREEN_W); game->stars[i].y=randf(0,SCREEN_H);
        game->stars[i].layer=randi(1,3);
        game->stars[i].speed=25.0f+game->stars[i].layer*26.0f;
        game->stars[i].size=game->stars[i].layer==3?2.2f:(game->stars[i].layer==2?1.5f:1.0f);
        game->stars[i].twinkle=randf(0,PI*2);
    }
}
static void spawnParticles(Game *game,float x,float y,int count,SDL_Color c,float force) {
    for(int n=0;n<count;n++) {
        for(int i=0;i<MAX_PARTICLES;i++) if(!game->particles[i].active) {
            float a=randf(0,PI*2), speed=randf(force*.2f,force);
            Particle *p=&game->particles[i]; p->active=true; p->x=x; p->y=y;
            p->vx=cosf(a)*speed; p->vy=sinf(a)*speed;
            p->life=p->maxLife=randf(.28f,.8f); p->size=randf(1.5f,4.5f); p->color=c; break;
        }
    }
}
static void spawnEntity(Game *game, EntityType type) {
    for(int i=0;i<MAX_ENTITIES;i++) if(!game->entities[i].active) {
        Entity *e=&game->entities[i]; memset(e,0,sizeof(*e));
        e->type=type; e->active=true; e->x=randf(65,SCREEN_W-65); e->y=-randf(38,155);
        e->phase=randf(0,PI*2); e->angle=randf(0,360);
        switch(type) {
            case ENT_ASTEROID: {
                float speedMultiplier = game->mode==MODE_ENDLESS ? 1.0f+game->elapsed*0.0035f : 1.0f;
                e->size=randf(45,77); e->vy=(randf(115,175)+game->stage*25.0f)*speedMultiplier; e->vx=randf(-30,30); e->spin=randf(-45,45); break;
            }
            case ENT_STAR: e->size=36; e->vy=randf(95,135)+game->stage*13.0f; e->vx=randf(-18,18); e->spin=randf(-22,22); break;
            case ENT_FUEL: e->size=35; e->vy=randf(90,125)+game->stage*12.0f; e->vx=randf(-25,25); e->spin=randf(-18,18); break;
            case ENT_CORE: e->size=36; e->vy=randf(100,140)+game->stage*12.0f; e->vx=randf(-20,20); e->spin=randf(-15,15); break;
            case ENT_PORTAL: e->size=106; e->x=randf(130,SCREEN_W-130); e->y=-105; e->vy=78+game->stage*6; e->vx=randf(-12,12); break;
            case ENT_DRONE: e->size=43; e->vy=randf(85,115); e->vx=randf(-48,48); e->spin=randf(-20,20); break;
        }
        return;
    }
}
static void clearEntities(Game *game) { for(int i=0;i<MAX_ENTITIES;i++) game->entities[i].active=false; }
static void initRun(Game *game) {
    memset(game->entities,0,sizeof(game->entities)); memset(game->particles,0,sizeof(game->particles));
    game->stage=1; game->cores=0; game->coreGoal=3; game->score=0;
    game->asteroidTimer=.7f; game->pickupTimer=.55f; game->droneTimer=8.0f; game->stageClearTimer=0; game->elapsed=0; game->portalSpawned=false;
    game->scoreRecorded=false; game->leaderboardOffset=0;
    game->ship.x=SCREEN_W*.5f; game->ship.y=SCREEN_H*.69f; game->ship.vx=game->ship.vy=0;
    game->ship.fuel=100; game->ship.health=3; game->ship.invulnerability=0; game->ship.shieldTime=0; game->ship.shieldCooldown=0; game->ship.tilt=0;
    game->state=STATE_PLAYING;
}
static float distance2(float x1,float y1,float x2,float y2) { float dx=x1-x2,dy=y1-y2; return dx*dx+dy*dy; }
static Texture *textureFor(EntityType type) {
    switch(type) {
        case ENT_ASTEROID:return &gAsteroid;
        case ENT_STAR:return &gStar;
        case ENT_FUEL:return &gFuel;
        case ENT_CORE:return &gCrystal;
        case ENT_PORTAL:return &gPortal;
        case ENT_DRONE:return &gDrone;
    }
    return &gStar;
}
static float radiusFor(EntityType type,float sz) {
    switch(type) { case ENT_ASTEROID:return sz*.34f; case ENT_STAR:return sz*.29f; case ENT_FUEL:return sz*.31f; case ENT_CORE:return sz*.30f; case ENT_PORTAL:return sz*.34f; case ENT_DRONE:return sz*.35f; }
    return sz*.3f;
}
static void damageShip(Game *game, Entity *e) {
    if (game->ship.invulnerability>0 || game->ship.shieldTime>0) {
        if (game->ship.shieldTime>0) spawnParticles(game,e->x,e->y,12,rgba(90,205,255,245),135);
        else spawnParticles(game,e->x,e->y,9,rgba(145,175,210,240),95);
        if (e->type==ENT_ASTEROID) e->active=false;
        return;
    }
    game->ship.health--;
    game->ship.invulnerability=1.65f;
    spawnParticles(game,game->ship.x,game->ship.y,22,rgba(255,102,120,255),190);
    e->active=false;
    if(game->ship.health<=0) game->state=STATE_GAME_OVER;
}
static void updateGame(Game *game,float dt,const bool *keys) {
    if(game->state==STATE_PLAYING) {
        game->elapsed+=dt;
        Spacecraft *s=&game->ship;
        float dx=0,dy=0;
        if(keys[SDL_SCANCODE_LEFT]||keys[SDL_SCANCODE_A])dx-=1;
        if(keys[SDL_SCANCODE_RIGHT]||keys[SDL_SCANCODE_D])dx+=1;
        if(keys[SDL_SCANCODE_UP]||keys[SDL_SCANCODE_W])dy-=1;
        if(keys[SDL_SCANCODE_DOWN]||keys[SDL_SCANCODE_S])dy+=1;
        float norm=sqrtf(dx*dx+dy*dy); if(norm>0){dx/=norm;dy/=norm;}
        bool boosting=(keys[SDL_SCANCODE_LSHIFT]||keys[SDL_SCANCODE_RSHIFT])&&s->fuel>0;
        float speed=boosting?510.0f:355.0f;
        s->vx=dx*speed; s->vy=dy*speed;
        s->x+=s->vx*dt; s->y+=s->vy*dt;
        if (s->x < 38) s->x = 38;
        if (s->x > SCREEN_W - 38) s->x = SCREEN_W - 38;
        if (s->y < 147) s->y = 147;
        if (s->y > SCREEN_H - 42) s->y = SCREEN_H - 42;
        s->tilt += (dx*12.0f-s->tilt)*fminf(1.0f,dt*8.5f);
        s->fuel-=dt*(boosting?4.1f:1.65f+game->stage*.18f);
        if(s->fuel<0)s->fuel=0;
        if(s->fuel<=0 && game->mode==MODE_MISSION){game->state=STATE_GAME_OVER;}
        if(s->invulnerability>0)s->invulnerability-=dt;
        if(s->shieldTime>0)s->shieldTime-=dt;
        if(s->shieldCooldown>0)s->shieldCooldown-=dt;

        game->asteroidTimer-=dt;
        if(game->asteroidTimer<=0){
            spawnEntity(game,ENT_ASTEROID);
            game->asteroidTimer=randf(.72f,1.15f)-game->stage*.10f;
            if(game->mode==MODE_ENDLESS)game->asteroidTimer/=(1.0f+game->elapsed*.0045f);
            float minAsteroidDelay=game->mode==MODE_ENDLESS?.28f:.34f;
            if(game->asteroidTimer<minAsteroidDelay)game->asteroidTimer=minAsteroidDelay;
        }
        game->pickupTimer-=dt;
        if(game->pickupTimer<=0){
            int r=randi(1,100);
            if(r<=31)spawnEntity(game,ENT_CORE); else if(r<=57)spawnEntity(game,ENT_FUEL); else spawnEntity(game,ENT_STAR);
            game->pickupTimer=randf(.8f,1.35f)-game->stage*.045f;
            if(game->mode==MODE_ENDLESS)game->pickupTimer/=(1.0f+game->elapsed*.0025f);
            float minPickupDelay=game->mode==MODE_ENDLESS?.48f:.5f;
            if(game->pickupTimer<minPickupDelay)game->pickupTimer=minPickupDelay;
        }
        game->droneTimer-=dt;
        if(game->droneTimer<=0){spawnEntity(game,ENT_DRONE);game->droneTimer=randf(10,15);}
        if(game->mode==MODE_MISSION && game->cores>=game->coreGoal && !game->portalSpawned){spawnEntity(game,ENT_PORTAL);game->portalSpawned=true;}

        for(int i=0;i<MAX_ENTITIES;i++) {
            Entity *e=&game->entities[i]; if(!e->active)continue;
            e->y+=e->vy*dt; e->x+=e->vx*dt;

            /* A gentle weave makes free-falling objects feel less mechanical. */

            e->x += sinf(e->phase + e->y*.008f)*11.0f*dt;
            e->angle+=e->spin*dt;
            if(e->x<36){e->x=36;e->vx=fabsf(e->vx);} if(e->x>SCREEN_W-36){e->x=SCREEN_W-36;e->vx=-fabsf(e->vx);}
            if(e->y>SCREEN_H+125) {
                if(e->type==ENT_PORTAL){e->y=-115;e->x=randf(120,SCREEN_W-120);} else e->active=false;
                continue;
            }
            float pr=distance2(s->x,s->y,e->x,e->y);
            float rr=radiusFor(e->type,e->size)+(e->type==ENT_PORTAL?12:13);
            if(pr<rr*rr) {
                switch(e->type) {
                    case ENT_ASTEROID: damageShip(game,e); break;
                    case ENT_STAR: game->score+=100; spawnParticles(game,e->x,e->y,12,rgba(255,205,85,255),120); e->active=false; break;
                    case ENT_FUEL: s->fuel=fminf(100.0f,s->fuel+31.0f); game->score+=35; spawnParticles(game,e->x,e->y,13,rgba(95,255,140,255),125); e->active=false; break;
                    case ENT_CORE: game->cores++; game->score+=250; spawnParticles(game,e->x,e->y,17,rgba(95,225,255,255),145); e->active=false; break;
                    case ENT_DRONE: game->score+=300; s->health=s->health<3?s->health+1:3; s->fuel=fminf(100,s->fuel+12); spawnParticles(game,e->x,e->y,18,rgba(255,167,72,255),145); e->active=false; break;
                    case ENT_PORTAL:
                        if(game->stage<3){game->state=STATE_STAGE_CLEAR;game->stageClearTimer=0;}
                        else game->state=STATE_WIN;
                        spawnParticles(game,e->x,e->y,36,rgba(95,205,255,255),220); e->active=false; break;
                }
            }
            if(game->state!=STATE_PLAYING)break;
        }
    }
    if (game->state == STATE_MENU || game->state == STATE_NAME_ENTRY) game->elapsed += dt;
    for(int i=0;i<MAX_STARS;i++) {
        float endlessStarSpeed=game->mode==MODE_ENDLESS && game->state==STATE_PLAYING ? fminf(100.0f,game->elapsed*.35f) : 0.0f;
        Star *st=&game->stars[i]; st->y+=(st->speed+(game->state==STATE_PLAYING?game->stage*7:0)+endlessStarSpeed)*dt;
        st->twinkle+=dt*(1.2f+st->layer*.65f);
        if(st->y>SCREEN_H+3){st->y=-4;st->x=randf(0,SCREEN_W);}
    }
    for(int i=0;i<MAX_PARTICLES;i++) {
        Particle *p=&game->particles[i]; if(!p->active)continue;
        p->life-=dt;if(p->life<=0){p->active=false;continue;}
        p->x+=p->vx*dt;p->y+=p->vy*dt;p->vx*=.985f;p->vy*=.985f;p->vy+=13*dt;
    }
    if(game->state==STATE_STAGE_CLEAR) {
        game->stageClearTimer+=dt;
        if(game->stageClearTimer>2.25f) {
            game->stage++;
            if(game->stage>3) game->state=STATE_WIN;
            else {
                game->cores=0;game->coreGoal=2+game->stage;game->portalSpawned=false;
                game->ship.fuel=fminf(100,game->ship.fuel+25);game->ship.health=game->ship.health<3?game->ship.health+1:3;
                game->ship.x=SCREEN_W*.5f;game->ship.y=SCREEN_H*.69f;game->ship.invulnerability=1.5f;
                clearEntities(game);game->asteroidTimer=.65f;game->pickupTimer=.45f;game->droneTimer=7;
                game->state=STATE_PLAYING;
            }
        }
    }
}

static void drawBackground(Game *game,float dt) {
    (void)dt;
    fillRect(0,0,SCREEN_W,SCREEN_H,rgba(4,7,24,255));
    if(gBackground.texture){SDL_FRect dst={0.0f,0.0f,(float)SCREEN_W,(float)SCREEN_H};SDL_RenderTexture(gRenderer,gBackground.texture,NULL,&dst);}
    fillRect(0,0,SCREEN_W,SCREEN_H,rgba(2,5,22,53));
    for(int i=0;i<MAX_STARS;i++) {
        Star *st=&game->stars[i];float tw=.60f+.40f*sinf(st->twinkle);
        Uint8 a=(Uint8)(95+150*tw);SDL_Color c;
        if(st->layer==3)c=rgba(168,220,255,a);else if(st->layer==2)c=rgba(147,169,236,a);else c=rgba(214,224,255,(Uint8)(a*.68f));
        fillCircle((int)st->x,(int)st->y,(int)(st->size*tw+.4f),c);
        if(st->layer==3 && tw>.92f){line((int)st->x-4,(int)st->y,(int)st->x+4,(int)st->y,rgba(180,225,255,95));line((int)st->x,(int)st->y-4,(int)st->x,(int)st->y+4,rgba(180,225,255,95));}
    }
}
static void drawEntity(Entity *e,float now) {
    float w=e->size,h=e->size;
    switch(e->type) {
        case ENT_ASTEROID: w=e->size*1.08f;h=e->size*.94f;break;
        case ENT_STAR: w=e->size;h=e->size;break;
        case ENT_FUEL: w=e->size*.78f;h=e->size*1.02f;break;
        case ENT_CORE: w=e->size*.76f;h=e->size*1.08f;break;
        case ENT_PORTAL: w=e->size*(1.0f+.055f*sinf(now*2.1f));h=e->size*(1.0f+.055f*sinf(now*2.1f));drawCircle((int)e->x,(int)e->y,(int)(e->size*.57f),rgba(87,135,255,85));break;
        case ENT_DRONE: w=e->size;h=e->size;break;
    }
    if(e->type==ENT_STAR||e->type==ENT_CORE)drawCircle((int)e->x,(int)e->y,(int)(e->size*.48f),rgba(90,204,255,45));
    if(e->type==ENT_CORE)drawTexture(&gOrb,e->x,e->y,e->size*1.16f,e->size*1.16f,-e->angle);
    if(e->type==ENT_PORTAL)drawTexture(&gOrb,e->x,e->y,e->size*.88f,e->size*.88f,-e->angle*.65);
    drawTexture(textureFor(e->type),e->x,e->y,w,h,e->angle);
}
static void drawHUD(Game *game) {
    panel(18,16,286,103,rgba(60,164,255,225));
    drawText("FUEL",34,31,2,rgba(218,236,255,255));
    char nbuf[32];snprintf(nbuf,sizeof(nbuf),"%02d%%",(int)game->ship.fuel);
    drawText(nbuf,235,32,2,rgba(183,255,210,255));
    SDL_Color fuelColor=game->ship.fuel<25?rgba(255,82,110,255):rgba(82,235,164,255);
    bar(34,52,250,12,game->ship.fuel/100.0f,fuelColor);
    drawText("HULL",34,76,2,rgba(218,236,255,255));
    for(int i=0;i<3;i++){
        SDL_Color hc=i<game->ship.health?rgba(255,85,119,255):rgba(79,89,122,180);
        fillCircle(114+i*25,84,7,hc);fillCircle(112+i*25,82,2,rgba(255,220,230,180));
    }
    drawText("SCORE",181,76,2,rgba(218,236,255,255));
    char scorebuf[24];snprintf(scorebuf,sizeof(scorebuf),"%06d",game->score);drawText(scorebuf,181,93,1,rgba(255,212,112,255));

    panel(444,17,392,72,rgba(93,126,255,210));
    if(game->mode==MODE_MISSION) {
        drawText("MISSION ROUTE",462,28,2,rgba(211,224,255,255));
        line(492,61,789,61,rgba(92,120,179,255));
        for(int s=1;s<=3;s++){
            int cx=493+(s-1)*148;bool done=s<game->stage;bool current=s==game->stage;
            if(done)fillCircle(cx,61,8,rgba(105,255,206,255));
            else if(current){fillCircle(cx,61,10,rgba(68,177,255,255));fillCircle(cx,61,5,rgba(235,250,255,255));}
            else {fillCircle(cx,61,7,rgba(57,69,108,255));drawCircle(cx,61,7,rgba(153,171,218,255));}
            char stg[8];snprintf(stg,sizeof(stg),"S%d",s);centeredText(stg,cx,73,1,current?rgba(132,222,255,255):rgba(175,188,222,255));
        }
        const char *sector = game->stage==1 ? "SECTOR 01 / NEBULA DRIFT" : (game->stage==2 ? "SECTOR 02 / CRYSTAL VEIL" : "SECTOR 03 / EVENT HORIZON");
        centeredText(sector, SCREEN_W/2, 98, 1, rgba(163,204,255,235));
    } else {
        centeredText("ENDLESS SURVIVAL",SCREEN_W/2,29,2,rgba(170,204,255,255));
        int seconds=(int)game->elapsed;
        char survival[32];snprintf(survival,sizeof(survival),"SURVIVED  %02d:%02d",seconds/60,seconds%60);
        centeredText(survival,SCREEN_W/2,57,2,rgba(113,237,255,255));
        float threat=1.0f+game->elapsed*.0035f;
        char threatbuf[32];snprintf(threatbuf,sizeof(threatbuf),"ASTEROID THREAT  %.1fX",threat);
        centeredText(threatbuf,SCREEN_W/2,82,1,rgba(255,190,117,255));
    }
    panel(976,16,286,103,rgba(255,197,78,220));
    if(game->mode==MODE_MISSION) {
        drawText("CURRENT OBJECTIVE",992,30,1,rgba(255,218,134,255));
        char goal[40];snprintf(goal,sizeof(goal),"ENERGY CORES  %d/%d",game->cores,game->coreGoal);
        drawText(goal,992,49,1,rgba(239,246,255,255));
        if(game->portalSpawned)drawText("PORTAL OPEN! REACH IT",992,69,1,rgba(113,224,255,255));
        else drawText("COLLECT CORES TO OPEN",992,69,1,rgba(182,202,238,255));
    } else {
        drawText("SURVIVAL OBJECTIVE",992,30,1,rgba(255,218,134,255));
        drawText("DODGE AND COLLECT",992,49,1,rgba(239,246,255,255));
        drawText("SPEED + DENSITY RISE",992,69,1,rgba(255,178,130,255));
    }
    drawText("E: PULSE SHIELD",992,88,1,game->ship.shieldCooldown<=0?rgba(111,229,255,255):rgba(123,138,177,255));

    panel(18,630,304,72,rgba(71,135,232,140));
    drawText("MOVE  WASD / ARROWS",32,644,1,rgba(212,229,255,255));
    drawText("BOOST  SHIFT",32,663,1,rgba(115,220,255,255));
    panel(972,630,290,72,rgba(71,135,232,140));
    drawText("E  PULSE SHIELD",988,644,1,rgba(144,236,255,255));
    drawText("P  PAUSE   R  RESTART",988,663,1,rgba(212,229,255,255));

    if(game->ship.shieldTime>0) {
        int rad=(int)(36+3*sinf(game->elapsed*11));drawCircle((int)game->ship.x,(int)game->ship.y,rad,rgba(91,222,255,190));drawCircle((int)game->ship.x,(int)game->ship.y,rad-4,rgba(66,149,255,95));
    }
    if(game->ship.invulnerability>0 && ((int)(game->elapsed*14)%2==0))return;
}
static void drawShip(Game *game) {
    Spacecraft *s=&game->ship;
    if(s->invulnerability>0 && ((int)(game->elapsed*13)%2==0))return;
    float flame=17+7*sinf(game->elapsed*24);
    if((fabsf(s->vx)+fabsf(s->vy)>0.1f)||(game->state==STATE_PLAYING)) {
        fillCircle((int)(s->x-10),(int)(s->y+31),5,rgba(255,115,55,140));
        fillCircle((int)(s->x+10),(int)(s->y+31),5,rgba(255,115,55,140));
        fillRect((int)(s->x-13),(int)(s->y+25),(int)4,(int)flame,rgba(255,123,58,205));
        fillRect((int)(s->x+9),(int)(s->y+25),(int)4,(int)flame,rgba(255,123,58,205));
        fillRect((int)(s->x-11),(int)(s->y+27),(int)2,(int)(flame*.75f),rgba(139,226,255,240));
        fillRect((int)(s->x+10),(int)(s->y+27),(int)2,(int)(flame*.75f),rgba(139,226,255,240));
    }
    drawTexture(&gShip,s->x,s->y,64,73,s->tilt);
}
static void drawParticles(Game *game) {
    for(int i=0;i<MAX_PARTICLES;i++){
        Particle *p=&game->particles[i];if(!p->active)continue;
        float f=p->life/p->maxLife;fillCircle((int)p->x,(int)p->y,(int)(p->size*(.35f+.65f*f)),rgba(p->color.r,p->color.g,p->color.b,(Uint8)(p->color.a*f)));
    }
}
static void drawOverlay(const char *title,const char *sub,const char *footer,SDL_Color accent) {
    fillRect(0,0,SCREEN_W,SCREEN_H,rgba(2,4,18,183));
    panel(275,226,730,270,accent);
    centeredText(title,SCREEN_W/2,267,4,rgba(240,248,255,255));
    centeredText(sub,SCREEN_W/2,331,2,accent);
    line(360,370,920,370,rgba(accent.r,accent.g,accent.b,115));
    centeredText(footer,SCREEN_W/2,404,1,rgba(200,217,246,255));
}
static int compareScores(const void *a,const void *b) {
    const ScoreEntry *sa=(const ScoreEntry *)a,*sb=(const ScoreEntry *)b;
    if(sa->score<sb->score)return 1;
    if(sa->score>sb->score)return -1;
    return strcmp(sa->name,sb->name);
}
static void loadLeaderboard(void) {
    free(gLeaderboard);gLeaderboard=NULL;gLeaderboardCount=0;
    FILE *file=fopen("leaderboard.csv","r");
    if(!file)return;
    char linebuf[256];
    while(fgets(linebuf,sizeof(linebuf),file)) {
        ScoreEntry item={0};
        if(sscanf(linebuf,"%31[^,],%d,%15[^\r\n]",item.name,&item.score,item.mode)!=3)continue;
        ScoreEntry *grown=(ScoreEntry *)realloc(gLeaderboard,(gLeaderboardCount+1)*sizeof(*gLeaderboard));
        if(!grown)break;
        gLeaderboard=grown;gLeaderboard[gLeaderboardCount++]=item;
    }
    fclose(file);
    if(gLeaderboardCount>1)qsort(gLeaderboard,gLeaderboardCount,sizeof(*gLeaderboard),compareScores);
}
static void recordScore(Game *game) {
    if(game->scoreRecorded || (game->state!=STATE_GAME_OVER && game->state!=STATE_WIN))return;
    const char *modeName=game->mode==MODE_ENDLESS?"ENDLESS":"MISSION";
    FILE *file=fopen("leaderboard.csv","a");
    if(file) {
        fprintf(file,"%s,%d,%s\n",game->playerName[0]?game->playerName:"PILOT",game->score,modeName);
        fclose(file);
    } else {
        fprintf(stderr,"Could not update leaderboard.\n");
    }
    game->scoreRecorded=true;
    game->leaderboardOffset=0;
    loadLeaderboard();
}
static void clampLeaderboardOffset(Game *game) {
    if(gLeaderboardCount<=LEADERBOARD_VISIBLE)game->leaderboardOffset=0;
    else if(game->leaderboardOffset>gLeaderboardCount-LEADERBOARD_VISIBLE)game->leaderboardOffset=gLeaderboardCount-LEADERBOARD_VISIBLE;
}
static void drawResultsLeaderboard(Game *game) {
    fillRect(0,0,SCREEN_W,SCREEN_H,rgba(1,3,16,205));
    SDL_Color accent=(game->state==STATE_WIN)?rgba(106,247,205,255):
                     (game->mode==MODE_ENDLESS?rgba(255,190,104,255):rgba(255,103,132,255));
    panel(205,28,870,662,accent);
    const char *title=game->state==STATE_WIN?"MISSION COMPLETE":
                      (game->mode==MODE_ENDLESS?"RUN COMPLETE":"MISSION FAILED");
    centeredText(title,SCREEN_W/2,49,3,rgba(240,248,255,255));
    char pilotLine[72],scoreLine[48];
    snprintf(pilotLine,sizeof(pilotLine),"PILOT: %s",game->playerName[0]?game->playerName:"PILOT");
    snprintf(scoreLine,sizeof(scoreLine),"FINAL SCORE: %d",game->score);
    drawText(pilotLine,252,100,2,rgba(205,228,255,255));
    drawText(scoreLine,760,100,2,rgba(255,211,124,255));
    line(245,133,1035,133,rgba(accent.r,accent.g,accent.b,140));
    centeredText("LEADERBOARD - ALL PLAYERS",SCREEN_W/2,146,2,rgba(145,220,255,255));
    drawText("RANK",250,181,1,rgba(161,186,229,255));
    drawText("PILOT",326,181,1,rgba(161,186,229,255));
    drawText("SCORE",725,181,1,rgba(161,186,229,255));
    drawText("MODE",890,181,1,rgba(161,186,229,255));
    line(248,198,1032,198,rgba(105,144,205,150));
    clampLeaderboardOffset(game);
    size_t visible=gLeaderboardCount>game->leaderboardOffset?gLeaderboardCount-game->leaderboardOffset:0;
    if(visible>LEADERBOARD_VISIBLE)visible=LEADERBOARD_VISIBLE;
    if(gLeaderboardCount==0)centeredText("NO SCORES SAVED YET",SCREEN_W/2,235,2,rgba(165,190,227,255));
    for(size_t row=0;row<visible;row++) {
        ScoreEntry *entry=&gLeaderboard[game->leaderboardOffset+row];
        int y=212+(int)row*31;
        if(row%2==0)fillRect(241,y-3,798,27,rgba(70,100,160,36));
        bool current=(strcmp(entry->name,game->playerName)==0 && entry->score==game->score);
        SDL_Color rowColor=current?rgba(129,255,218,255):rgba(223,234,255,245);
        char rank[16],score[24];
        snprintf(rank,sizeof(rank),"%03zu",game->leaderboardOffset+row+1);
        snprintf(score,sizeof(score),"%06d",entry->score);
        drawText(rank,250,y,1,rowColor);
        drawText(entry->name,326,y,1,rowColor);
        drawText(score,725,y,1,rowColor);
        drawText(entry->mode,890,y,1,current?rgba(255,212,125,255):rgba(166,197,239,255));
    }
    char range[48];
    if(gLeaderboardCount==0)snprintf(range,sizeof(range),"0 SCORES");
    else snprintf(range,sizeof(range),"SHOWING %zu-%zu OF %zu",game->leaderboardOffset+1,
                  game->leaderboardOffset+visible,gLeaderboardCount);
    centeredText(range,SCREEN_W/2,540,1,rgba(165,190,227,255));
    centeredText("UP / DOWN: SCROLL ALL SCORES",SCREEN_W/2,564,1,rgba(124,225,255,255));
    centeredText("ENTER: MAIN MENU     R: REPLAY",SCREEN_W/2,588,1,rgba(255,211,124,255));
}
static void drawMenu(Game *game) {
    fillRect(0,0,SCREEN_W,SCREEN_H,rgba(1,3,15,55));

    /* Atmospheric orbital rings behind the title. */
    
    for(int r=115;r<=185;r+=18)drawCircle(SCREEN_W/2,SCREEN_H/2-38,r,rgba(94,134,255,(Uint8)(25+(r%3)*8)));
    drawTexture(&gShip,SCREEN_W/2,SCREEN_H/2+5,124,141,-5*sinf(game->elapsed));
    centeredText("STARBOUND",SCREEN_W/2,107,7,rgba(231,244,255,255));
    centeredText("ORBITAL RESCUE",SCREEN_W/2,176,3,rgba(105,214,255,255));
    panel(230,470,820,166,rgba(91,165,255,185));
    centeredText("CHOOSE YOUR FLIGHT MODE",SCREEN_W/2,483,2,rgba(222,237,255,255));
    SDL_Color missionEdge=game->menuChoice==0?rgba(108,239,207,255):rgba(91,165,255,160);
    SDL_Color endlessEdge=game->menuChoice==1?rgba(255,198,103,255):rgba(91,165,255,160);
    panel(275,515,350,54,missionEdge);
    panel(655,515,350,54,endlessEdge);
    centeredText("1  MISSION MODE",450,533,2,game->menuChoice==0?rgba(126,255,220,255):rgba(200,219,250,255));
    centeredText("2  ENDLESS SURVIVAL",830,533,2,game->menuChoice==1?rgba(255,211,124,255):rgba(200,219,250,255));
    centeredText("LEFT / RIGHT SELECT     ENTER CONFIRM",SCREEN_W/2,583,1,rgba(116,224,255,255));
    centeredText("MISSION: 3 STAGES     ENDLESS: SURVIVE AS LONG AS YOU CAN",SCREEN_W/2,603,1,rgba(177,198,234,220));
    drawText("WASD / ARROWS MOVE   SHIFT BOOST   E SHIELD",325,669,1,rgba(177,198,234,200));
}
static void drawNameEntry(Game *game) {
    fillRect(0,0,SCREEN_W,SCREEN_H,rgba(2,4,18,165));
    panel(250,205,780,310,rgba(82,176,255,230));
    centeredText("IDENTIFY YOUR PILOT",SCREEN_W/2,238,3,rgba(240,248,255,255));
    centeredText(game->mode==MODE_MISSION?"MISSION MODE SELECTED":"ENDLESS SURVIVAL SELECTED",SCREEN_W/2,290,2,
                 game->mode==MODE_MISSION?rgba(112,225,255,255):rgba(255,200,112,255));
    centeredText("ENTER YOUR NAME",SCREEN_W/2,337,1,rgba(196,217,250,255));
    panel(355,365,570,58,rgba(109,173,255,220));
    if(game->playerName[0]) {
        int width=textWidth(game->playerName,2);
        drawTextShadow(game->playerName,SCREEN_W/2-width/2,384,2,rgba(255,255,255,255));
        if(((int)(game->elapsed*2)%2)==0)fillRect(SCREEN_W/2+width/2+5,381,3,19,rgba(104,240,255,255));
    } else {
        centeredText("TYPE NAME HERE",SCREEN_W/2,386,2,rgba(124,151,196,230));
    }
    centeredText("LETTERS, NUMBERS, SPACES, - AND _   /   MAX 31 CHARACTERS",SCREEN_W/2,443,1,rgba(173,198,238,255));
    centeredText("ENTER TO START     BACKSPACE TO EDIT     ESC TO GO BACK",SCREEN_W/2,475,1,rgba(255,211,124,255));
}
static void render(Game *game,float dt) {
    drawBackground(game,dt);
    if(game->state==STATE_MENU){drawMenu(game);SDL_RenderPresent(gRenderer);return;}
    if(game->state==STATE_NAME_ENTRY){drawNameEntry(game);SDL_RenderPresent(gRenderer);return;}
    if(game->state==STATE_GAME_OVER || game->state==STATE_WIN) {
        drawResultsLeaderboard(game);SDL_RenderPresent(gRenderer);return;
    }
    for(int i=0;i<MAX_ENTITIES;i++)if(game->entities[i].active)drawEntity(&game->entities[i],game->elapsed);
    drawShip(game);drawParticles(game);drawHUD(game);
    if(game->state==STATE_PAUSED)drawOverlay("MISSION PAUSED","SYSTEMS ON STANDBY","PRESS P OR ESC TO RESUME",rgba(101,202,255,255));
    else if(game->state==STATE_STAGE_CLEAR) {
        char title[32];snprintf(title,sizeof(title),"STAGE %d COMPLETE",game->stage);
        drawOverlay(title,"WORMHOLE TRANSIT INITIATED","NEXT SECTOR LOADING...",rgba(111,245,214,255));
    }
    else if(game->state==STATE_GAME_OVER)drawOverlay("MISSION FAILED","SHIP SYSTEMS OFFLINE","PRESS R TO TRY AGAIN  /  ENTER MENU",rgba(255,103,132,255));
    else if(game->state==STATE_WIN)drawOverlay("MISSION COMPLETE","ALL THREE SECTORS SECURED","PRESS R TO FLY AGAIN  /  ENTER MENU",rgba(113,247,206,255));
    SDL_RenderPresent(gRenderer);
}

static bool initSDL(void) {
    if(!SDL_Init(SDL_INIT_VIDEO)){fprintf(stderr,"SDL init failed: %s\n",SDL_GetError());return false;}
    gWindow=SDL_CreateWindow("STARBOUND: ORBITAL RESCUE",SCREEN_W,SCREEN_H,SDL_WINDOW_RESIZABLE);
    if(!gWindow){fprintf(stderr,"Window creation failed: %s\n",SDL_GetError());return false;}
    SDL_SetWindowPosition(gWindow,SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED);
    gRenderer=SDL_CreateRenderer(gWindow,NULL);
    if(!gRenderer)gRenderer=SDL_CreateRenderer(gWindow,"software");
    if(!gRenderer){fprintf(stderr,"Renderer creation failed: %s\n",SDL_GetError());return false;}
    SDL_SetRenderVSync(gRenderer,1);
    SDL_SetRenderLogicalPresentation(gRenderer,SCREEN_W,SCREEN_H,SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawBlendMode(gRenderer,SDL_BLENDMODE_BLEND);
    bool ok=true;
    ok &= loadTexture(&gBackground,"assets/space_background.png");
    ok &= loadTexture(&gShip,"assets/spacecraft.png");
    ok &= loadTexture(&gAsteroid,"assets/asteroid.png");
    ok &= loadTexture(&gStar,"assets/energy_star.png");
    ok &= loadTexture(&gFuel,"assets/fuel_cell.png");
    ok &= loadTexture(&gCrystal,"assets/energy_crystal.png");
    ok &= loadTexture(&gOrb,"assets/energy_orb.png");
    ok &= loadTexture(&gPortal,"assets/portal.png");
    ok &= loadTexture(&gDrone,"assets/supply_drone.png");
    return ok;
}
static void cleanup(void) {
    destroyTexture(&gBackground);destroyTexture(&gShip);destroyTexture(&gAsteroid);destroyTexture(&gStar);destroyTexture(&gFuel);destroyTexture(&gCrystal);destroyTexture(&gOrb);destroyTexture(&gPortal);destroyTexture(&gDrone);
    if (gRenderer) SDL_DestroyRenderer(gRenderer);
    if (gWindow) SDL_DestroyWindow(gWindow);
    free(gLeaderboard);gLeaderboard=NULL;gLeaderboardCount=0;
    SDL_Quit();
}
static void openMenu(Game *game) {
    SDL_StopTextInput(gWindow);
    game->state=STATE_MENU;game->elapsed=0;game->playerName[0]='\0';game->menuChoice=0;
    clearEntities(game);memset(game->particles,0,sizeof(game->particles));
}
static void beginNameEntry(Game *game) {
    game->mode=game->menuChoice==1?MODE_ENDLESS:MODE_MISSION;
    game->playerName[0]='\0';game->state=STATE_NAME_ENTRY;game->elapsed=0;
    SDL_StartTextInput(gWindow);
}
static void appendNameText(Game *game,const char *text) {
    if(!text)return;
    size_t len=strlen(game->playerName);
    while(*text && len<sizeof(game->playerName)-1) {
        unsigned char ch=(unsigned char)*text++;
        if(ch>='a'&&ch<='z')ch=(unsigned char)toupper(ch);
        bool letter=(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9');
        if(letter||ch=='-'||ch=='_')game->playerName[len++]=(char)ch;
        else if(ch==' ' && len>0 && game->playerName[len-1]!=' ')game->playerName[len++]=' ';
    }
    game->playerName[len]='\0';
}
static void removeNameCharacter(Game *game) {
    size_t len=strlen(game->playerName);
    if(len>0)game->playerName[len-1]='\0';
}
static void confirmNameAndStart(Game *game) {
    size_t len=strlen(game->playerName);
    while(len>0 && game->playerName[len-1]==' ')game->playerName[--len]='\0';
    if(len==0)return;
    SDL_StopTextInput(gWindow);
    initRun(game);
}

int main(int argc,char **argv) {
    (void)argc;(void)argv;
    srand((unsigned int)time(NULL));
    if(!initSDL()){cleanup();return 1;}
    memset(&g,0,sizeof(g));g.running=true;g.state=STATE_MENU;g.mode=MODE_MISSION;g.menuChoice=0;initStars(&g);loadLeaderboard();
    Uint64 last=SDL_GetPerformanceCounter();
    while(g.running) {
        SDL_Event ev;
        while(SDL_PollEvent(&ev)) {
            if(ev.type==SDL_EVENT_QUIT)g.running=false;
            if(ev.type==SDL_EVENT_TEXT_INPUT && g.state==STATE_NAME_ENTRY) {
                appendNameText(&g,ev.text.text);
                continue;
            }
            if(ev.type==SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
                SDL_Keycode key=ev.key.key;
                if(g.state==STATE_NAME_ENTRY) {
                    if(key==SDLK_ESCAPE){SDL_StopTextInput(gWindow);g.state=STATE_MENU;g.elapsed=0;}
                    else if(key==SDLK_BACKSPACE)removeNameCharacter(&g);
                    else if(key==SDLK_RETURN||key==SDLK_KP_ENTER)confirmNameAndStart(&g);
                    continue;
                }
                if(g.state==STATE_MENU) {
                    if(key==SDLK_ESCAPE)g.running=false;
                    else if(key==SDLK_LEFT)g.menuChoice=0;
                    else if(key==SDLK_RIGHT)g.menuChoice=1;
                    else if(key==SDLK_1){g.menuChoice=0;beginNameEntry(&g);}
                    else if(key==SDLK_2){g.menuChoice=1;beginNameEntry(&g);}
                    else if(key==SDLK_RETURN||key==SDLK_SPACE)beginNameEntry(&g);
                    continue;
                }
                if(g.state==STATE_GAME_OVER||g.state==STATE_WIN) {
                    if(key==SDLK_UP){if(g.leaderboardOffset>0)g.leaderboardOffset--;}
                    else if(key==SDLK_DOWN){g.leaderboardOffset++;clampLeaderboardOffset(&g);}
                    else if(key==SDLK_PAGEUP){g.leaderboardOffset=g.leaderboardOffset>LEADERBOARD_VISIBLE?g.leaderboardOffset-LEADERBOARD_VISIBLE:0;}
                    else if(key==SDLK_PAGEDOWN){g.leaderboardOffset+=LEADERBOARD_VISIBLE;clampLeaderboardOffset(&g);}
                    else if(key==SDLK_RETURN||key==SDLK_ESCAPE)openMenu(&g);
                    else if(key==SDLK_R)initRun(&g);
                    continue;
                }
                if(key==SDLK_ESCAPE){if(g.state==STATE_PAUSED)g.state=STATE_PLAYING;else if(g.state==STATE_PLAYING)g.state=STATE_PAUSED;else openMenu(&g);}
                else if(g.state==STATE_PLAYING&&key==SDLK_P)g.state=STATE_PAUSED;
                else if(g.state==STATE_PAUSED&&key==SDLK_P)g.state=STATE_PLAYING;
                else if(g.state==STATE_PLAYING&&key==SDLK_E&&g.ship.shieldCooldown<=0){g.ship.shieldTime=2.25f;g.ship.shieldCooldown=8.0f;spawnParticles(&g,g.ship.x,g.ship.y,16,rgba(82,224,255,255),125);}
                else if((g.state==STATE_PLAYING||g.state==STATE_PAUSED)&&key==SDLK_R)initRun(&g);
            }
        }
        Uint64 now=SDL_GetPerformanceCounter();
        float dt=(float)((double)(now-last)/(double)SDL_GetPerformanceFrequency());last=now;
        if(dt>.04f)dt=.04f;
        const bool *keys=SDL_GetKeyboardState(NULL);
        updateGame(&g,dt,keys);
        recordScore(&g);
        render(&g,dt);
    }
    cleanup();return 0;
}
