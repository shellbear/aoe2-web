// ihookkeyandcommands.cpp: the constructor and the destructor of the hooks'
// interface (ihookkeyandcommands.h), which add the object to the game's
// hooks and take it out. The whole unit: 0x759890 to 0x759900.

#include "ihookkeyandcommands.h"

#include "game/game.h"

// 0x759890
IHookKeyAndCommands::IHookKeyAndCommands()
{
    if (g_game != NULL)
        g_game->AddHookKeyAndCommands(this);
}

// 0x7598b0
IHookKeyAndCommands::~IHookKeyAndCommands()
{
    if (g_game != NULL)
        g_game->OnHookKeyAndCommandsDestroyed(this);
}
