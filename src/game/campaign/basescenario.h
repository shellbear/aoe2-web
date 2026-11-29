// basescenario.h: a scenario as the game reads it (the players, their places
// and states, the movie it opens with), and the game's own scenario that
// derives from it (TribeScenario, game/campaign/tribescenario.h).
//
// Original path: not known; game/campaign/basescenario.h is provisional,
// after the class and the Definitive Edition's Game/Campaign/BaseScenario.h.
// The class name is from RTTI (BaseScenario, derived from RefCounted). Its
// virtual table adds two slots to RefCounted's: slot 2 (0x545460) and slot 3
// (0x5471f0), whose meanings are not known yet (the Definitive Edition's
// read and write); slot 1 is its destructor (0x544820). The layout is from
// the constructor, its reset and destructor; every name is ours.

#pragma once

#include <stddef.h>

#include "engine/core/refcounted.h"
#include "engine/result.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"

#include <array>
#include <memory>
#include <vector>

// A text a scenario gives as a number of the string tables, or as the text
// itself when the number is -2 (the Definitive Edition's TYPE_102cea754).
// 0x10 bytes; its constructor is kept out of line for the arrays (0x544300).
class Stream;

struct ScenarioText {
    ScenarioText() : m_textId(-2) {}
    // Inline: the world's load makes one of -2 and "" for no scenario.
    ScenarioText(int textId, const char *text) : m_textId(textId), m_text(text) {}
    // A number and a text taken from the value (the scenario editor's).
    ScenarioText(int textId, String text) : m_textId(textId), m_text(static_cast<String &&>(text)) {}

    // The text of its number in the player's language ("" for none), or the
    // text itself. Inline, defined in game/ui/tribeobjectivesdialog.cpp, its
    // one user, which expands it twice and kept a copy out of line
    // (0x818db0).
    inline const char *getText() const;
    // The text itself, its number -2 (the scenario's load gives the players'
    // names of an old file this way).
    void setText(String text)
    {
        m_textId = -2;
        m_text = text;
    }
    // 0x548e90 and 0x548d30: its number and its text (as
    // WriteShortLengthNoNullTerminator writes one) into a saved game.
    Result writeStringId(Stream *stream) const;
    Result writeNonLocalizedString(Stream *stream) const;
    // 0x546f30 and 0x546d90: read back (the scenario's load).
    Result readStringId(Stream *stream);
    Result readNonLocalizedString(Stream *stream);
    // Its number and the text of the number (inline, defined in
    // game/campaign/basescenario.cpp: the load's players' names; and the
    // same in game/ui/scenarioeditorscreen.cpp, where 0x66c0c0 is its copy
    // kept out of line).
    inline void setStringId(int textId);

    int m_textId;               // +0x0, -2 for m_text
    String m_text;              // +0x4
};

class DibPicture;
class DlcOptions;
class Stream;
class World;

// 0x744 bytes. The members' names follow the Definitive Edition's (its
// per-player vectors are arrays of 16 here).
class BaseScenario : public RefCounted {
public:
    // A new scenario of the content (the world passes its own).
    BaseScenario(const ref_ptr<const DlcOptions> &dlcOptions);    // 0x543fe0
    virtual ~BaseScenario();    // slot 1, 0x544820 (deleting), 0x544470
    // Slot 2 (0x545460): the scenario read back from a saved game, what
    // slot 3 wrote (the world's load calls it on a new scenario).
    virtual Result load(Stream *stream);
    // Slot 3 (0x5471f0): the scenario's part of a saved game (the
    // Definitive Edition's write); the world's save passes itself.
    virtual Result write(World *world, Stream *outfile);

    // Every player's entries back to their defaults, the texts emptied (but
    // the loss movie's).
    void reset();               // 0x544910
    // The six messages of the scenario editor's messages tab. Inline; the
    // editor takes their addresses (game/ui/scenarioeditorscreen.cpp), so
    // copies of them lie there: 0x66ae00, 0x66ae10, 0x66b100, 0x66ae30,
    // 0x66ae20 and 0x66b0f0.
    ScenarioText *getDescriptionText() { return &m_description; }
    ScenarioText *getHintsText() { return &m_hints; }
    ScenarioText *getWinMessageText() { return &m_winMessage; }
    ScenarioText *getLossMessageText() { return &m_lossMessage; }
    ScenarioText *getHistoricalNotesText() { return &m_historicalNotes; }
    ScenarioText *getScoutMessageText() { return &m_scoutMessage; }
    // 0x545000: the number of its players that have a state (that play),
    // returned in memory.
    ScenarioPlayerIndexNoGaia getActivePlayerCount() const;
    // 0x544fa0: the number of its players that play and are humans (of
    // type 1), a plain unsigned number.
    unsigned int getHumanPlayerCount();
    // 0x545380: the name of the file of a place's AI rules, a copy (a
    // computer player's name when it goes by its script). The executable
    // passes the index as a plain number, unlike getPlaceName's.
    String getAiRulesFileName(unsigned int index);
    // 0x545400: the name the scenario gives a place's player (a text's
    // number, or the text itself for -2).
    const ScenarioText *getPlaceName(ScenarioPlayerIndexNoGaia index);
    // 0x545050: the file of the AI rules of a place's player: none (and a
    // success) when the scenario names none; else the name's base, the
    // embedded rules written to the temporary files' directory as
    // "<base>.per" when the scenario holds them, or else the loose file
    // looked for among the content's AI scripts (a failure when it cannot
    // be found). The base goes into `file` on success.
    Result getOrExtractPlayerAiRulesFileName(ScenarioPlayerIndexNoGaia index, String *file);
    // 0x544850: a place's player's posture (0 to 5; 0 for another number),
    // which the world player gives its AI as its personality.
    int getPlayerPosture(ScenarioPlayerIndexNoGaia index);
    // 0x545440: whether a player has a state.
    bool isPlayerActive(ScenarioPlayerIndexNoGaia index) const;
    // 0x545420: a place's type (m_playerTypes).
    int getPlayerType(ScenarioPlayerIndexNoGaia index);
    // 0x5448f0: a place's civilization.
    int getPlayerCivilization(ScenarioPlayerIndexNoGaia index);
    // 0x544cd0: the general victory condition of conquest.
    void setVictoryConquest(bool value);
    // 0x544d20: a player's state (0 for one that does not play); the
    // scenario editor's screen sets it for the number of players chosen.
    void setPlayerState(ScenarioPlayerIndexNoGaia index, int state);
    // The scenario editor's setters and getter of a place's AI rules, type,
    // civilization and name (m_aiRulesFileNames, m_aiRulesTypes,
    // m_playerCivilizations, m_playerTypes, m_playerNames).
    void setAiRulesFileName(ScenarioPlayerIndexNoGaia index, const String &name);  // 0x544ce0
    void setAiRulesType(ScenarioPlayerIndexNoGaia index, unsigned char type);      // 0x544d00
    void setPlayerCivilization(ScenarioPlayerIndexNoGaia index, int civilization); // 0x544d40
    void setPlayerType(ScenarioPlayerIndexNoGaia index, int type);                 // 0x544d60
    unsigned char getAiRulesType(ScenarioPlayerIndexNoGaia index);                 // 0x5448d0
    void setPlaceName(ScenarioPlayerIndexNoGaia index, ScenarioText name);         // 0x547170
    // 0x5448c0: whether conquest wins (BaseWorld's slot 13).
    bool getVictoryConquest();
    // 0x544f10: appends a text to its description (the world's new game
    // gives it the text of the game's settings) and drops its objectives
    // (-2).
    void setDescription(const char *text);

    std::array<ScenarioText, 16> m_playerNames;                 // +0x8
    std::array<String, 16> m_buildListFileNames;                // +0x108
    std::array<std::vector<char>, 16> m_buildListFileData;      // +0x1c8
    std::array<String, 16> m_cityPlanFileNames;                 // +0x288
    std::array<std::vector<char>, 16> m_cityPlanFileData;       // +0x348
    unsigned char m_aiRulesTypes[16];               // +0x408, 1
    std::array<String, 16> m_aiRulesFileNames;                  // +0x418
    std::array<std::vector<char>, 16> m_aiRulesFileData;        // +0x4d8
    float m_version;                                // +0x598
    int m_playerPostures[16];                       // +0x59c
    int m_playerTypes[16];                          // +0x5dc
    int m_playerCivilizations[16];                  // +0x61c, getPlayerCivilization
    int m_playerStates[16];     // +0x65c, 0 for a player that does not play
    // The description; -2 for no objectives (the game's start).
    ScenarioText m_description;                     // +0x69c
    ScenarioText m_hints;                           // +0x6ac
    ScenarioText m_winMessage;                      // +0x6bc
    ScenarioText m_lossMessage;                     // +0x6cc
    ScenarioText m_historicalNotes;                 // +0x6dc
    ScenarioText m_scoutMessage;                    // +0x6ec
    String m_scenarioName;                          // +0x6fc
    String m_winMovie;                              // +0x708
    String m_lossMovie;                             // +0x714
    String m_movie;             // +0x720, the movie the scenario opens with
    String m_missionBitmap;                         // +0x72c
    bool m_victoryConquest;     // +0x738
    std::unique_ptr<DibPicture> m_missionPicture;  // +0x73c
    ref_ptr<const DlcOptions> m_dlcOptions;         // +0x740
};

#if AOE2_LAYOUT_CHECKS
static_assert(sizeof(ScenarioText) == 0x10, "");
static_assert(offsetof(BaseScenario, m_aiRulesTypes) == 0x408, "");
static_assert(offsetof(BaseScenario, m_version) == 0x598, "");
static_assert(offsetof(BaseScenario, m_playerStates) == 0x65c, "");
static_assert(offsetof(BaseScenario, m_scenarioName) == 0x6fc, "");
static_assert(offsetof(BaseScenario, m_movie) == 0x720, "");
static_assert(offsetof(BaseScenario, m_victoryConquest) == 0x738, "");
static_assert(offsetof(BaseScenario, m_dlcOptions) == 0x740, "");
static_assert(sizeof(BaseScenario) == 0x744, "");
#endif
