// taiactns.h: the actions of the AI scripts (`(build house)`, `(train
// villager)`...): the table of their names the world defines into the
// script reader, and their functions.
//
// Original path: game/ai/taiactns.cpp (source anchor); the header's name
// follows. Every name here is ours.

#pragma once

#include "engine/reflect/pending.h"

class AIExpert;
class World;
class WorldPlayerIndexPhantomType;
typedef TypedIndex<WorldPlayerIndexPhantomType, unsigned int, 9, 0xffffffff> WorldPlayerIndexIncludingGaia;

// The world and the reader the actions work with (0xadc7f8, 0xadc7fc), set
// by the table.
extern World *g_aiActionWorld;
extern AIExpert *g_aiActionExpert;

// The actions' table: makes the AI's log (once), then defines the actions
// of the language, each of a later version only from that version on, and
// the UserPatch ones (__cdecl, given the world and the reader).
void defineAIScriptActions(World *world, AIExpert *ai);     // 0x4e7a60
// The UserPatch actions and the operators of their arithmetic (`c:+`,
// `s:min`, `g:neg`...).
void defineAIScriptUserPatchActions(World *world, AIExpert *ai);   // 0x4e8100

// The player whose rules' actions run next, and its AI's build,
// information and tactical modules (0xadc800 to 0xadc80c), set before each
// pass of the player's rules (the strategy AI's update), with 0xadc6f0
// cleared.
extern class WorldPlayer *g_aiActionPlayer;     // 0xadc800
extern class TribeBuildAIModule *g_aiActionBuildAI;     // 0xadc804
extern class TribeInformationAIModule *g_aiActionInformationAI; // 0xadc808
extern class TribeTacticalAIModule *g_aiActionTacticalAI;   // 0xadc80c
extern int g_aiActionUnk;                       // 0xadc6f0
void setAIActionPlayer(WorldPlayer *player);    // 0x4e8560 (__cdecl)

// The value of a fact by its number (the UserPatch's fact numbers: 0
// game-time, 5 to 8 the resources, 19 the age, 25 and 26 unit-type-count
// and its total, 28 and 29 building-type-count and its total, 30 the
// population...) for an argument (a type, a player, a resource...); -1 for
// one it does not know. The facts and up-get-fact ask it. __cdecl.
int getAIFactValue(int fact, int parameter);                // 0x4e3e90
// The function called for the players of a set (the scripts' any-ally,
// every-enemy...: -101 to -207) with `value` (passed on as it is: the
// fact values pass an address, acknowledge-taunt its taunt).
void forAIPlayerSet(int players, void (*function)(int player, int *value), int *value);   // 0x4e4e30
// The player a set's fact held for (this-any-ally 101 to this-any-neutral
// 111) while the rule that asked runs, else -1.
int getAIRememberedPlayer(int which);                       // 0x4e4d00
// What the players' sets ask of a player (by its index) as the actions'
// player sees it: a computer (or a human) allied with it (not itself),
// enemy or neutral; an enemy; a human.
int isAIAlly(WorldPlayerIndexIncludingGaia player);            // 0x4e6050
int isAIComputerAlly(WorldPlayerIndexIncludingGaia player);    // 0x4e6080
int isAIComputerEnemy(WorldPlayerIndexIncludingGaia player);   // 0x4e60d0
int isAIComputerNeutral(WorldPlayerIndexIncludingGaia player); // 0x4e6110
int isAIEnemy(WorldPlayerIndexIncludingGaia player);           // 0x4e6150
int isAIHuman(WorldPlayerIndexIncludingGaia player);           // 0x4e6180
int isAIHumanAlly(WorldPlayerIndexIncludingGaia player);       // 0x4e61a0
int isAIHumanEnemy(WorldPlayerIndexIncludingGaia player);      // 0x4e61f0
int isAIHumanNeutral(WorldPlayerIndexIncludingGaia player);    // 0x4e6230
int isAINeutral(WorldPlayerIndexIncludingGaia player);        // 0x4e6270
// The player of a set (`any-ally`...: entry 0 to 10) a fact held for, with
// the rule that asked (the rule's number), for the actions that name the
// set's player again (this-any-ally...).
void rememberAIFactPlayer(int entry, int player);   // 0x4e62a0
// The UserPatch's arithmetic operators (c:=, s:+, g:max...: 0 to 35): the
// kind of their operand (1 a strategic number, 2 a goal, 0 a constant), and
// the base operator (1 = to 12 %/, 0 for none).
int aiMathOperandKind(int op);                              // 0x4e3cc0
// The comm players (1 to 8) an AI's chat goes to (9 bytes, returned by
// value).
struct AIChatRecipients {
    AIChatRecipients() : m_players() {}
    // Every place (Gaia's too) set to `all` (the chat-to-all actions').
    explicit AIChatRecipients(bool all)
    {
        for (int i = 0; i < 9; i++)
            m_players[i] = all;
    }

    bool m_players[9];
};
// The chat's recipients for its allies: each comm player whose world
// player is allied with the actions' player both ways, while both have
// their flag +0xf8 set.
AIChatRecipients getAIAllyChatRecipients();                 // 0x4e3d10
// The chat's recipients for its enemies: each comm player (not Gaia's, nor
// one without a world player) whose world player is not an ally both ways
// with both flags +0xf8 set (0x4e3dd0).
AIChatRecipients getAIEnemyChatRecipients();
// The comm players that play the world player of an index (none for
// Gaia, 0), 0x4e4b30.
AIChatRecipients getAIPlayerChatRecipients(WorldPlayerIndexIncludingGaia player);
// As forAIPlayerSet, for an action of two more arguments (0x4e5340).
void forAIPlayerSet2(int players, void (*function)(int player, int value1, int value2), int value1, int value2);
// As forAIPlayerSet, for an action of three more arguments (0x4e5880).
void forAIPlayerSet3(int players, void (*function)(int player, int value1, int value2, int value3), int value1,
                     int value2, int value3);
// The buffer a chat's text is read into (0xadc6f8, 256 characters).
extern char g_aiChatText[0x100];
int aiMathBaseOperator(int op);                             // 0x4e4ba0
// An operand of a kind (1 a strategic number, 2 a goal) of the player whose
// actions run: the action globals' copy of aiOperandValue.
int aiActionOperandValue(int kind, int operand);            // 0x4e4c70
// An operand of another player's AI: its strategic number (kind 1) or its
// goal (kind 2, numbered from 1); 0 for another kind (0x4e4cb0).
int aiPlayerOperandValue(int kind, int operand, WorldPlayer *player);

// The actions written, with their arguments (the rule engine passes them
// as ints, __cdecl).
void actionBuild(int type);                             // 0x4e63b0
void actionBuildForward(int type);                      // 0x4e63d0
void actionDisableSelf();                               // 0x4e71c0
void actionEnableTimer(int timer, int seconds);         // 0x4e7210
void actionEnableWallPlacement(int ring);               // 0x4e7240
void actionGenerateRandomNumber(int range);             // 0x4e7260
void actionReleaseEscrow(int resource);                 // 0x4e72e0
void actionResearch(int tech);                          // 0x4e7300
void actionSetDifficultyParameter(int parameter, int value); // 0x4e73e0
void actionSetEscrowPercentage(int resource, int percent); // 0x4e7440
void actionSetGoal(int goal, int value);                // 0x4e7460
void actionSetStrategicNumber(int number, int value);   // 0x4e7530
void actionUpJumpRule(int offset);                      // 0x4e9a10
void actionUpModifyGoal(int goal, int op, int value);   // 0x4e9a30
void actionUpModifySn(int number, int op, int value);   // 0x4e9c00
void actionAcknowledgeEvent(int type, int event);       // 0x4e6310
void actionAcknowledgeTaunt(int player, int taunt);     // 0x4e6330
void actionAttackNow();                                 // 0x4e63a0
void actionBuyCommodity(int resource);                  // 0x4e6570
void actionDisableTimer(int timer);                     // 0x4e71d0
void actionSellCommodity(int resource);                 // 0x4e73b0
void actionChatToAlliesUsingId(int id);                 // 0x4e6a80
void actionUpGetFact(int fact, int parameter, int goal);    // 0x4e8cd0

// The rest of the actions' functions (0x4e62a0-0x4ea45f; all written): each
// carries an action out with its arguments, declared with as many ints as
// the action is defined with (the script engine calls them so; in the
// browser a call through a pointer must match the function's type).
// do-nothing, set-author-name, -email, -version and up-get-object-data are
// the linker's one empty body (0x44a090).
void actionSkyboxClearSignal(int signal);       // 0x4e62d0
void actionSkyboxSetNameMode(int mode);         // 0x4e62f0
void actionBuildGate(int ring);                 // 0x4e63f0
void actionBuildWall(int ring, int type);       // 0x4e64b0
void actionCcAddResource(int resource, int amount);     // 0x4e65a0
void actionChatDebug(int text);                 // 0x4e65c0
void actionChatLocal(int text);                 // 0x4e6640
void actionChatLocalToSelf(int text);                   // 0x4e66d0
void actionChatLocalUsingId(int id);            // 0x4e6770
void actionChatLocalUsingRange(int first, int count); // 0x4e6810
void actionChatToAll(int text);                         // 0x4e68c0
void actionChatToAllUsingId(int id);                    // 0x4e6940
void actionChatToAllUsingRange(int first, int count); // 0x4e69e0
void actionChatToAllies(int text);     // 0x4e6a10
void actionChatToAlliesUsingRange(int first, int count); // 0x4e6b00
void actionChatToEnemies(int text);                     // 0x4e6b30
void actionChatToEnemiesUsingId(int id);        // 0x4e6ba0
void actionChatToEnemiesUsingRange(int first, int count); // 0x4e6c20
void actionChatToPlayer(int player, int text);         // 0x4e6c50
void actionChatToPlayerUsingId(int player, int id);    // 0x4e6d10
void actionChatToPlayerUsingRange(int player, int first, int count); // 0x4e6dd0
void actionChatTrace(int value);                // 0x4e6e00
void actionClearTributeMemory(int player, int resource); // 0x4e6ee0
void actionDeleteBuilding(int type);                    // 0x4e6fb0
void actionDeleteUnit(int type);                        // 0x4e7080
void actionDisableRule(int name);               // 0x4e71a0
void actionEnableRule(int name);                // 0x4e71f0
void actionLog(int text);                       // 0x4e7290
void actionLogTrace(int value);                 // 0x4e72c0
void actionResign();                            // 0x4e7360
void actionSetDoctrine(int doctrine);           // 0x4e7420
void actionSetSharedGoal(int goal, int value);  // 0x4e7480
void actionSetSignal(int signal);               // 0x4e74a0
void actionSetStance(int player, int stance);          // 0x4e74c0
void actionSpy();                               // 0x4e7670
void actionTaunt(int taunt);                    // 0x4e76b0
void actionTauntUsingRange(int first, int count); // 0x4e7730
void actionTrain(int type);                     // 0x4e77d0
void actionTributeToPlayer(int player, int resource, int amount); // 0x4e7990
void actionUpAssignBuilders(int masterKind, int master, int countKind, int count); // 0x4e85a0
void actionUpBuild(int place, int escrow, int kind, int type); // 0x4e85e0
void actionUpChatDataToAll(int text, int kind, int value); // 0x4e86d0
void actionUpChatDataToPlayer(int player, int text, int kind, int value); // 0x4e8710
void actionUpChatDataToSelf(int text, int kind, int value); // 0x4e87a0
void actionUpDropResources(int type, int kind, int value); // 0x4e8800
void actionUpFindPlayer(int stance, int method, int goal); // 0x4e89a0
void actionUpGetFactMax(int players, int fact, int parameter, int goal); // 0x4e8d00
void actionUpGetFactMin(int players, int fact, int parameter, int goal); // 0x4e9000
void actionUpGetFactSum(int players, int fact, int parameter, int goal); // 0x4e9300
void actionUpGetFocusFact(int fact, int parameter, int goal);  // 0x4e9470
void actionUpGetPlayerFact(int player, int fact, int parameter, int goal); // 0x4e94f0
void actionUpGetTargetFact(int fact, int parameter, int goal); // 0x4e9570
void FUN_004e95f0(int, int, int, int);  // 0x4e95f0, up-get-threat-data
void FUN_004e9690(int);                 // 0x4e9690, up-get-treaty-data
void FUN_004e96d0(int, int, int);
void actionUpRequestHunters(int kind, int count); // 0x4e9dc0
void actionUpResetUnit(int kind, int type);        // 0x4e9de0
void actionUpRetaskGatherers(int resource, int kind, int count); // 0x4e9e90
void actionUpRetreatNow();                      // 0x4e9ec0
void actionUpSendScout(int group, int position); // 0x4e9ed0
void actionUpSetPlacementData(int player, int object, int kind, int value); // 0x4ea300
