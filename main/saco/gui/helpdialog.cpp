#include "main.h"
#include "gui/helpdialog.h"

#include "game/scripting.h"
#include "gui/gui.h"

// 0x0006b560
CHelpDialog::CHelpDialog(IDirect3DDevice9* device)
{
    this->m_pD3DDevice = device;
}

// 0x0006b570
void CHelpDialog::Draw()
{
    if (!pDialog->active)
        pDialog->Show(1, 0, "SA-MP Keys:", szHelpDialogText, "OK", "", FALSE);
}
