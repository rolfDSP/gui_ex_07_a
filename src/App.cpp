#include "App.h"
#include "MainFrame.h"

wxIMPLEMENT_APP(App);

bool App::OnInit()
{
    if (!wxApp::OnInit())
        return false;

    SetAppName("WxGuiExample");

    auto* frame = new MainFrame("wxWidgets GUI Example");
    frame->Show(true);
    SetTopWindow(frame);
    return true;
}
