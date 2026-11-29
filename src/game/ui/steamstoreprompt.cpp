// steamstoreprompt.cpp: the questions that offer to open the Steam store
// (steamstoreprompt.h). Reconstructed but for the std::function members the
// compiler makes: the question for a data set the game setup screen asks
// (0x7043c0), the one for the packages a file lacks (0x704440) and the
// question itself (0x704730).
//
// Original path: not known (provisional). The file runs from 0x7041d0 to
// 0x704a10 or so: the store question's lambda's std::function members
// (0x7041d0, 0x704250, 0x704300 and the slots 0x704910 to 0x7049e0, which the
// lambdas below make), sprintf_s's instance for 2048 bytes (0x704380), then
// the questions. Its data are the store's address and the two messages
// (0xaae3b8 to 0xaae3c0) and the text at 0xaae3c4 that 0x704440 reads.

#include "game/ui/steamstoreprompt.h"

#include <stdio.h>

#include <functional>

#include <steam/steam_api.h>

#include "Decomp/Placeholders.h"
#include "engine/localization/localizationmanager.h"
#include "engine/reflect/pending.h"
#include "engine/strings/strings.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "game/dlc/dlcpackage.h"

// 0xaae3b8, 0xaae3bc, 0xaae3c0.
const char *s_storeAddress = "http://store.steampowered.com/app/";
const char *s_mustPurchaseMessage = "IDS_STEAM_UI_YOU_MUST_PURCHASE_ONE_OF_THE_DLCS";
const char *s_mustInstallMessage = "IDS_STEAM_UI_YOU_MUST_INSTALL_THIS_DLC";

// 0x423f10 (static initialiser 460)
// At 0xaae3c4; the message of the question for the packages a file lacks
// (0x704440).
static LocalizedString s_mustInstallOrPurchaseMessage("IDS_STEAM_UI_YOU_MUST_INSTALL_OR_PURCHACE_THE_FOLLOWING_DLCS");

// 0x7043c0
void promptDataSetFromStore(Panel *unused, SteamApp::SubscriptionState state)
{
    char url[2048];
    sprintf_s(url, "%s%d", s_storeAddress, 221380);
    const char *message;
    if (state == SteamApp::UNSUBSCRIBED)
        message = g_localization->GetString(s_mustPurchaseMessage);
    else
        message = g_localization->GetString(s_mustInstallMessage);
    promptSteamStore(unused, message != NULL ? message : "", url);
}

// The text of a localized string (the language's GetString of its number or
// key, "" for none, the text itself when it is not looked up). Inline: the
// executable expands it at each use, as game/dlc/dlcpackage.cpp's.
static __forceinline const char *localizedText(const LocalizedString &text)
{
    if (!text.m_isLocalized)
        return text.m_keyOrText.cString();
    const char *found;
    if (text.m_id != -2) {
        _itoa_s(text.m_id, DAT_00ada368, 100, 10);
        found = g_localization->GetString(DAT_00ada368);
    } else {
        if (text.m_keyOrText.Length() == 0)
            return "";
        found = g_localization->GetString(text.m_keyOrText.cString());
    }
    return found != NULL ? found : "";
}

// 0x704440
// The packages not installed, by name after the message; the store's page
// of the only one's first application, else the game's (221380).
void promptPackagesFromStore(Panel *unused, const std::vector<ref_ptr<DlcPackage> > &packages)
{
    std::vector<ref_ptr<DlcPackage> > missing;
    for (const ref_ptr<DlcPackage> &package : packages) {
        if (package.pointer->GetSubscriptionState() != SteamApp::INSTALLED)
            missing.push_back(package);
    }
    String text(localizedText(s_mustInstallOrPurchaseMessage));
    text += "\n";
    bool first = true;
    for (const ref_ptr<DlcPackage> &package : missing) {
        if (first)
            first = false;
        else
            text += ", ";
        text += localizedText(package.pointer->m_name);
    }
    int appId = 221380;
    if (missing.size() == 1)
        appId = missing[0].pointer->m_apps[0]->m_appId;
    String url("%s%d", s_storeAddress, appId);
    promptSteamStore(unused, text.cString(), url.cString());
}

// 0x704730, 0x704930 (lambda)
void promptSteamStore(Panel *unused, const char *message, const char *url)
{
    char buffer[2048];
    const char *question = g_localization->GetString("IDS_STEAM_UI_GO_TO_STEAM_STORE_QUESTION");
    sprintf_s(buffer, "%s\n\n%s", message, question != NULL ? question : "");
    String address(url);
    String text(buffer);
    g_screenStack->getTop()->popupYesNoDialog(
        text, [address] { SteamFriends()->ActivateGameOverlayToWebPage(address.cString()); }, [] {});
}
