// The files a game will read, told to the page ahead (docs/web-assets.md,
// "Files fetched ahead"). A game reads a unit's picture when it first
// draws it (RGE_Sprite::loadShape) and a sound when it first plays it, each
// by a request the game waits for. When a game begins, on a page that asks
// (Module.wantFiles, set by platform/web/demo/preload.js for a site packed
// with tools/pack.py full --fetch game), this walks the game's own tables
// from outside: every player of the world (Gaia too), each of its master
// objects (its civilization's kinds of unit and building), their sprites
// (standing, dying, walking, attacking, building, their damage's, their
// tasks', each sprite's deltas) and their sounds; and gives the page the
// files' names: a sprite's picture is "<its number>.slp", a sound's file
// "<its number>.wav". The page fetches those behind the game. Nothing of
// the game's is changed, and a name the page does not find is left to the
// game's own request.
//
// The names come in two lists, in the order to fetch them: first those of
// the objects that are on the map as the game begins (every player's
// objects: its town centre, villagers and scout, Gaia's sheep, deer, trees
// and mines), which a player meets in the first minutes; then the rest of
// the players' kinds.
//
// Called from WebLauncherPoll (launcher.cpp), each turn of the game's loop.

#include <windows.h>

#include <emscripten.h>

#include <stdio.h>

#include <set>
#include <string>
#include <vector>

#include "engine/render/sprite.h"
#include "game/basegame.h"
#include "game/baseworld.h"
#include "game/game.h"
#include "game/ui/gamescreen.h"
#include "game/world/worldplayer.h"
#include "m_s_obj.h"
#include "masterobject.h"
#include "obj_list.h"
#include "stat_obj.h"
#include "rgesound.h"
#include "task.h"
#include "tmasterobject.h"

EM_JS(int, WebWantsFiles, (void), {
    return typeof Module.wantFiles === 'function' ? 1 : 0;
});

EM_JS(void, WebWantFiles, (const char *first, const char *rest), {
    var list = function (text) { text = UTF8ToString(text); return text ? text.split('\n') : []; };
    Module.wantFiles(list(first), list(rest));
});

namespace {
struct Wanted {
    BaseWorld *world;
    std::set<const RGE_Sprite *> sprites;
    std::set<const RGE_Sound *> sounds;
    std::set<std::string> known;
    std::vector<std::string> names;     // in the order found

    void name(const char *text)
    {
        if (known.insert(text).second)
            names.push_back(text);
    }

    void sound(const RGE_Sound *sound)
    {
        if (sound == NULL || !sounds.insert(sound).second)
            return;
        for (const RGE_Sound_Info &info : sound->m_infos) {
            char name[32];
            if (info.m_resource > 0) {
                snprintf(name, sizeof(name), "%d.wav", info.m_resource);
                this->name(name);
            }
        }
    }

    void sprite(const RGE_Sprite *sprite)
    {
        if (sprite == NULL || !sprites.insert(sprite).second)
            return;
        if (sprite->m_slp > 0) {
            char name[32];
            snprintf(name, sizeof(name), "%d.slp", sprite->m_slp);
            this->name(name);
        }
        sound(sprite->m_sound);
        if (sprite->m_angleSoundsUsed && sprite->m_angleSounds != NULL) {
            for (int angle = 0; angle < sprite->m_angleCount; angle++)
                for (int i = 0; i < 3; i++)
                    sound(sprite->m_angleSounds[angle].m_sounds[i]);
        }
        // A delta names another sprite of the world by its number.
        if (sprite->m_deltas != NULL) {
            for (int i = 0; i < sprite->m_deltaCount; i++) {
                int id = sprite->m_deltas[i].m_spriteId;
                if (id >= 0 && static_cast<size_t>(id) < world->m_sprites.size())
                    this->sprite(world->m_sprites[id].pointer);
            }
        }
    }

    // A master object's own sprites and sounds, by its class (m_masterType:
    // 10 static, 20 animated, 25 doppleganger, 30 moving, 40 action, 50
    // combat, 60 missile, 70 a creatable unit, 80 a building, 90 a tree).
    void master(RGE_Master_Static_Object *master)
    {
        if (master == NULL)
            return;
        sprite(master->m_standingSprite);
        sprite(master->m_standingSprite2);
        sprite(master->m_dyingSprite);
        sprite(master->m_undeadSprite);
        sound(master->m_selectionSound);
        sound(master->m_trainSound);
        sound(master->m_dyingSound);
        sound(master->m_damageSound);
        if (master->m_damageSprites != NULL) {
            for (int i = 0; i < master->m_damageSpriteCount; i++)
                sprite(master->m_damageSprites[i].sprite);
        }
        int type = master->m_masterType;
        if (type < 30 || type == 90)
            return;
        RGE_Master_Moving_Object *moving = static_cast<RGE_Master_Moving_Object *>(master);
        sprite(moving->m_walkingSprite);
        sprite(moving->m_runningSprite);
        if (type < 40)
            return;
        RGE_Master_Action_Object *action = static_cast<RGE_Master_Action_Object *>(master);
        sound(action->m_attackSound);
        sound(action->m_moveSound);
        if (action->m_tasks != NULL && action->m_tasks->m_tasks != NULL) {
            for (int i = 0; i < action->m_tasks->m_count; i++) {
                const RGE_Task *task = action->m_tasks->m_tasks[i];
                if (task == NULL)
                    continue;
                sprite(task->m_movingSprite);
                sprite(task->m_proceedingSprite);
                sprite(task->m_workingSprite);
                sprite(task->m_carryingSprite);
                sound(task->m_gatherSound);
                sound(task->m_depositSound);
            }
        }
        if (type < 50)
            return;
        sprite(static_cast<RGE_Master_Combat_Object *>(master)->m_attackSprite);
        if (type != 70 && type != 80)
            return;
        sprite(static_cast<TRIBE_Master_Combat_Object *>(master)->m_garrisonGraphic);
        if (type != 80)
            return;
        TRIBE_Master_Building_Object *building = static_cast<TRIBE_Master_Building_Object *>(master);
        sound(building->m_constructionSound);
        sprite(building->m_constructionGraphic);
        sprite(building->m_snowGraphic);
        sound(building->m_transformSound);
    }
};

int s_asked = -1;
BaseWorld *s_told = NULL;
}

void WebPrefetchPoll()
{
    // The page is told when a game begins and ends (Module.inGame): while
    // one is on it asks before the tab is closed or loaded again
    // (shell.html), so that a slip of the hand does not lose the game.
    static int s_inGame = -1;
    int inGame = g_gameScreen != NULL ? 1 : 0;
    if (inGame != s_inGame) {
        s_inGame = inGame;
        EM_ASM({ Module.inGame = $0 != 0; }, inGame);
    }
    if (s_asked == 0)
        return;
    // A game is on: its screen is made, so its world and players are whole.
    if (g_game == NULL || g_gameScreen == NULL)
        return;
    BaseWorld *world = g_game->world.get();
    if (world == NULL || world == s_told || world->m_players.empty())
        return;
    if (s_asked < 0) {
        s_asked = WebWantsFiles();
        if (s_asked == 0)
            return;
    }
    s_told = world;
    Wanted wanted;
    wanted.world = world;
    // What is on the map first: each player's objects, by their masters.
    int objects = 0;
    for (const std::shared_ptr<WorldPlayer> &player : world->m_players) {
        WorldPlayerBase *base = player.get();
        if (base == NULL || base->m_objects == NULL || base->m_objects->m_list == NULL)
            continue;
        for (int i = 0; i < base->m_objects->m_count; i++) {
            RGE_Static_Object *object = base->m_objects->m_list[i];
            if (object != NULL && object->m_master != NULL) {
                wanted.master(object->m_master);
                objects++;
            }
        }
    }
    size_t onMap = wanted.names.size();
    int masters = 0;
    for (const std::shared_ptr<WorldPlayer> &player : world->m_players) {
        WorldPlayerBase *base = player.get();
        if (base == NULL || base->m_masterObjects == NULL)
            continue;
        for (int i = 0; i < base->m_masterObjectCount; i++) {
            if (base->m_masterObjects[i] != NULL) {
                wanted.master(base->m_masterObjects[i]);
                masters++;
            }
        }
    }
    std::string first, rest;
    for (size_t i = 0; i < wanted.names.size(); i++) {
        std::string &list = i < onMap ? first : rest;
        if (!list.empty())
            list += '\n';
        list += wanted.names[i];
    }
    printf("prefetch: %d objects on the map name %d files; %d players' %d master objects: %d sprites, %d sounds, "
           "%d files named in all\n",
           objects, static_cast<int>(onMap), static_cast<int>(world->m_players.size()), masters,
           static_cast<int>(wanted.sprites.size()), static_cast<int>(wanted.sounds.size()),
           static_cast<int>(wanted.names.size()));
    if (!wanted.names.empty())
        WebWantFiles(first.c_str(), rest.c_str());
}
