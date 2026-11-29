// toolmanager.cpp: the developer tools' command line and their tables. Partly
// reconstructed: only what the file's static initialisers make; the tools
// themselves are replaced (docs/reconstruction.md: the browser has none).
//
// Original path: not known (provisional). The file runs from about 0x7c5a30 to
// ToolManager::destroy (0x7cbaa0); its static initialisers are 493 to 511
// (0x424fa0 to 0x4257d0). Its data are 0xaae5f4 to 0xaae654 and 0xaf54a0 to
// 0xaf5888.
//
// The lambdas' bodies are the tools (0x7cb2e0 to 0x7cb560, 0x7cb080): nothing
// reaches them, since no command line in a browser gives the options and
// nothing adds the two categories to the command line here: the adder is in
// the code not written.

#include <string>
#include <utility>
#include <vector>

#include "engine/core/commandline.h"
#include "engine/strings/strings.h"
#include "libraryinstances.h"

// The executable calls std::string's constructor from a text (0x465ac0) out
// of line (lever dj): the separators' and the code pages'
// initialisers to 1.000 (0x425000 from 0.569); 0x425280, which the executable
// expands, drops (its note).
LIBRARY_INSTANCE(std::basic_string<char, std::char_traits<char>, std::allocator<char> >::basic_string(const char *))

// Not rewritten: stops if reached, which no browser command line can do.
void FUN_007cb390();                    // the check of the languages' files
void FUN_007cb2e0(const String &);      // the check of a language's file
void FUN_007cb560();                    // the report on the languages' files
void FUN_007cb230(const String &);      // the report on a language's file
void FUN_007cb450();                    // the regression tests
void FUN_007cb080(const String &);      // a regression test

// 0x424fa0 (static initialiser 493)
// Texts "\\" of the file's, which nothing reads. The table below's values
// are checked against the executable's stores (11 entries).
static std::string s_separator493("\\", 1);   // 0xaae5f4
// 0x424fc0 (static initialiser 494)
static std::string s_separator494 = "\\";     // 0xaae60c
// 0x424fe0 (static initialiser 495)
static std::string s_separator495("\\");      // 0xaf54a0

// A language of the game's files and its Windows code page.
struct LanguageCodePage {
    std::string language;
    int codePage;
};

// 0x425000 (static initialiser 496)
// The languages' code pages (0xaf54b8), read at 0x7c8636 and 0x7ca30b.
static std::vector<LanguageCodePage> s_languageCodePages = {
    {"br", 1252}, {"de", 1252}, {"en", 1252}, {"es", 1252}, {"fr", 1252}, {"it", 1252},
    {"jp", 932},  {"ko", 949},  {"nl", 1252}, {"ru", 1251}, {"zh", 936},
};

// 0x425200 (static initialiser 497)
static std::string s_separator497("\\");      // 0xaf54c4
// 0x425220 (static initialiser 498)
static std::string s_separator498("\\");      // 0xaf54dc
// 0x425240 (static initialiser 499)
static std::string s_separator499("\\");      // 0xaf54f4
// 0x425260 (static initialiser 500)
static std::string s_separator500("\\");      // 0xaf550c
// 0x425280 (static initialiser 501)
// Same 0.625 (0.706 without lever dj, which the file's other
// initialisers need): here the executable inlined the constructor wholly
// (its size and room are in the image, the text copied by memcpy and
// ended), where this build calls the constructor's out-of-line copy: the
// same text, the same object. Such a "\\" std::string is
// most likely a header's static that each file including it makes, which
// would explain the three ways its initialisers here are compiled.
static std::string s_separator501("\\");      // 0xaae624
// 0x4252b0 (static initialiser 502)
static std::string s_separator502("\\", 1);   // 0xaae63c
// 0x4252d0 (static initialiser 503)
static std::string s_separator503("\\");      // 0xaf5544

// 0x4254d0 (static initialiser 504)
static CommandLineCategory s_preInitTools("Pre-Init Tools");   // 0xaf555c
// 0x4256b0 (static initialiser 505)
static FlagCommandLineHandler s_locVerify(&s_preInitTools, "LOC_VERIFY",
                                          "Checks syntax of all translated string files.",
                                          [] { FUN_007cb390(); });   // 0xaf5598
// 0x425740 (static initialiser 506)
static StringCommandLineHandler s_locVerifyLang(&s_preInitTools, "LOC_VERIFY_LANG",
                                                "Checks syntax of a translated string file.",
                                                [](const String &language) { FUN_007cb2e0(language); });   // 0xaf5608
// 0x4252f0 (static initialiser 507)
static FlagCommandLineHandler s_locReport(&s_preInitTools, "LOC_REPORT", "Compare and markup against english.",
                                          [] { FUN_007cb560(); });   // 0xaf5680
// 0x425380 (static initialiser 508)
static StringCommandLineHandler s_locReportLang(&s_preInitTools, "LOC_REPORT_LANG",
                                                "Compare specifc language and markup against english.",
                                                [](const String &language) { FUN_007cb230(language); });   // 0xaf56f0
// 0x425410 (static initialiser 509)
static CommandLineCategory s_postInitTools("Post-Init Tools");   // 0xaf5768
// 0x425620 (static initialiser 510)
static FlagCommandLineHandler s_runRegressionTests(&s_postInitTools, "RUN_REGRESSION_TESTS",
                                                   "Run regression tests on game data from previous versions of the game.",
                                                   [] { FUN_007cb450(); });   // 0xaf57a8
// 0x425590 (static initialiser 511)
static StringCommandLineHandler s_runRegressionTest(&s_postInitTools, "RUN_REGRESSION_TEST",
                                                    "Run specific regression tests on game data from previous versions of the game.  Takes the regression directory of a specific test.",
                                                    [](const String &test) { FUN_007cb080(test); });   // 0xaf5818
