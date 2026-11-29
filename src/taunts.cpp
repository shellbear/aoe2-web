// taunts.cpp: the taunts (taunts.h): the constructor and the destructor,
// which the chat's call, the chat's look at a message (0x84b1c0, 0x84b550,
// 0x84b5e0) and the playing of a taunt (0x84b2a0).
//
// Original path: not known (provisional). The file starts at 0x84b140 with
// the constructor (the function in front of it, 0x84add0, belongs to
// RGE_Task_List's file); its end is not settled.

#include "taunts.h"

#include <ctype.h>
#include <string.h>

#include "Decomp/Placeholders.h"
#include "engine/filesystem.h"
#include "engine/filesystem/filepath.h"
#include "engine/resource/resourcename.h"
#include "engine/sound/soundmanager.h"
#include "engine/strings/strings.h"

// 0x84b140
// The taunts are off when option 15 of the registry is 1.
TauntPlayer::TauntPlayer()
{
    m_disabled = g_registryOptions->getNumberOption(15) != 1;
}

// 0x4726a0 (the linker folded it with other code of the same bytes)
// Lets go of the taunts playing.
TauntPlayer::~TauntPlayer()
{
}

// 0x84b1c0
// The number a message starts with (blanks skipped), when that is above 0 and
// the text starts with a digit; 0 otherwise.
int TauntPlayer::parseTauntNumber(const char *message)
{
    if (message == NULL || *message == '\0')
        return 0;
    String text(message);
    text.TrimLeft();
    int number = text.ToInt(0);
    if (number <= 0 || text.Length() == 0 || !isdigit(text[0]))
        number = 0;
    return number;
}

// 0x84b2a0
// The first file "NN *.mp3" of the taunts' folder (the number in two
// digits at least) is streamed and started (without a look at whether
// the sound was made); false when the taunts are off, the number is not
// 1 to 999 or no file matches. With no sound manager nothing plays, but a
// file found still gives true.
bool TauntPlayer::playTaunt(int number)
{
    if (m_disabled || (unsigned int)(number - 1) > 998)
        return false;
    String pattern("%.2d *.mp3", number);
    std::vector<TFileInfo> files;
    g_fileSystem->FindAllMatchingFiles(pattern.cString(), StoragePoint::LOC_TAUNT, &files, (FindFlags)0x41);
    bool found;
    if (files.size() == 0) {
        found = false;
    } else {
        if (g_soundManager != NULL) {
            ref_ptr<Sound> sound = g_soundManager->createStreamingSound(
                ResourceName(FilePath(StoragePoint::LOC_TAUNT, files[0].name)), 2, 1);
            sound.pointer->start();
        }
        found = true;
    }
    return found;
}

// 0x84b550
int TauntPlayer::handleChatMessage(const char *message, bool fromLocal)
{
    if (message == NULL || *message == '\0')
        return 0;
    if (_strnicmp(message, "!MUTE", 5) == 0 && fromLocal)
        setDisabled(true);
    if (_strnicmp(message, "!UNMUTE", 7) == 0 && fromLocal)
        setDisabled(false);
    if (m_disabled)
        return 0;
    int number = parseTauntNumber(message);
    if (number > 0)
        playTaunt(number);
    return number;
}

// 0x84b5e0
void TauntPlayer::setDisabled(bool disabled)
{
    m_disabled = disabled;
    g_registryOptions->setNumberOption(15, disabled ^ 1);
    g_registryOptions->writeOptions();
}
