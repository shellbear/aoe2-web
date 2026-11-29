// workshoptransferdialog.h: the dialog that shows the transfers of Steam
// Workshop mods (WorkshopTransferDialog, by RTTI). Partly reconstructed: only
// the function that adds its command-line category is declared.
//
// Original path: not known; game/ui/workshoptransferdialog.cpp is
// provisional, after the class.

#pragma once

class CommandLine;
class String;

// The name of a state of the dialog's transfer, "WTM_UNKNOWN" for none
// (0x720ef0). The name is ours.
const String &workshopTransferStateName(int state);

// Adds the category "WorkshopTransferDialog", which has no options, to the
// command line (0x7227c0). The name is ours (game/ui/workshoptransferdialog.cpp
// says what it must sort between).
void installWorkshopTransferDialogOptions(CommandLine *commandLine);
