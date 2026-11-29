// streamingsounds.cpp: the list of the streamed sounds (streamingsounds.h).
// Partly reconstructed: the constructor and destructor, which the sound
// manager's run, the adding and taking out of a player, the counting and
// stopping of a resource's players, and the instances of the list's template
// the file holds.
//
// The file runs from 0x46d5e0 to 0x46d920: it starts with a constructor
// behind StaticSound's file (whose last function, 0x46d5d0, has a name in
// lower case), and StreamingSoundPlayer's file starts at 0x46d920 with the
// instances of templates it needs and its constructor (0x46d9e0).

#include "engine/sound/streamingsounds.h"

#include <stddef.h>

#include "engine/core/intrusivelist.h"

// 0x46d5e0
StreamingSoundList::StreamingSoundList()
{
}

// 0x46d630
template
IntrusiveList<StreamingSoundPlayer, &StreamingSoundPlayer::m_streamLink>::~IntrusiveList();

// 0x46d640
StreamingSoundList::~StreamingSoundList()
{
    m_players.RemoveAll();
}

// 0x46d6a0
template
StreamingSoundPlayer *IntrusiveList<StreamingSoundPlayer, &StreamingSoundPlayer::m_streamLink>::GetNext(
    StreamingSoundPlayer *element);

// 0x46d6c0
template
void IntrusiveList<StreamingSoundPlayer, &StreamingSoundPlayer::m_streamLink>::Append(StreamingSoundPlayer *element);

// 0x46d710
template
void IntrusiveList<StreamingSoundPlayer, &StreamingSoundPlayer::m_streamLink>::Remove(StreamingSoundPlayer *element);

// 0x46d770
template
void IntrusiveList<StreamingSoundPlayer, &StreamingSoundPlayer::m_streamLink>::RemoveAll();

// 0x46d7c0
template
IntrusiveListLink<StreamingSoundPlayer> *IntrusiveList<StreamingSoundPlayer,
    &StreamingSoundPlayer::m_streamLink>::ToLink(StreamingSoundPlayer *element);

// 0x46d7d0
void StreamingSoundList::add(StreamingSoundPlayer *player)
{
    if (player != NULL)
        m_players.Append(player);
}

// Whether a player plays a resource and was made with a +0x30. Inline: the
// two functions below expand it. The player's resource is asked of its own
// class's slot 3, which the executable calls directly.
static inline bool playsResource(StreamingSoundPlayer *player, const ResourceName &name, int unk)
{
    const ResourceName *playing = player->StreamingSoundPlayer::getResourceName();
    return name.m_resourceId == playing->m_resourceId && name.m_resourceType == playing->m_resourceType
           && playing->m_filePath.m_storagePoint == name.m_filePath.m_storagePoint
           && playing->m_filePath.m_fileName == name.m_filePath.m_fileName && player->getUnk0x30() == unk;
}

// 0x46d7f0
void StreamingSoundList::stopPlayers(const ResourceName &name, int unk)
{
    for (StreamingSoundPlayer *player = m_players.GetFirst(); player != NULL; player = m_players.GetNext(player)) {
        if (playsResource(player, name, unk)) {
            player->setFade(0.2f, 0.2f);
            player->fadeOut();
        }
    }
}

// 0x46d880
int StreamingSoundList::countPlayers(const ResourceName &name, int unk)
{
    int count = 0;
    for (StreamingSoundPlayer *player = m_players.GetFirst(); player != NULL; player = m_players.GetNext(player)) {
        if (playsResource(player, name, unk))
            count++;
    }
    return count;
}

// 0x46d900
void StreamingSoundList::remove(StreamingSoundPlayer *player)
{
    if (player != NULL)
        m_players.Remove(player);
}
