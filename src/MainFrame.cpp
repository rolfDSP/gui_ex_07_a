#include "MainFrame.h"
#include "KnobDemoDialog.h"

#include <wx/datetime.h>

namespace
{
    enum
    {
        ID_Greet = wxID_HIGHEST + 1,
        ID_KnobDemo,
    };

    wxString BuildType()
    {
#ifdef APP_DEBUG_BUILD
        return "Debug";
#else
        return "Release";
#endif
    }

    wxString OsType()
    {
#ifdef __WXMSW__
        return "Windows";
#else
        return "Linux";
#endif
    }
}

MainFrame::MainFrame(const wxString& title)
    : wxFrame(nullptr, wxID_ANY, title, wxDefaultPosition, wxSize(640, 420))
{
    // ---- Menu bar ---------------------------------------------------------
    auto* fileMenu = new wxMenu;
    fileMenu->Append(ID_Greet, "&Greet\tCtrl-G", "Say hello");
    fileMenu->Append(wxID_CLEAR, "&Clear log\tCtrl-L", "Clear the log window");
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_EXIT);

    auto* demoMenu = new wxMenu;
    demoMenu->Append(ID_KnobDemo, "&Custom Control (Knob)...\tCtrl-K",
                     "Show the custom KnobCtrl widget");

    auto* helpMenu = new wxMenu;
    helpMenu->Append(wxID_ABOUT);

    auto* menuBar = new wxMenuBar;
    menuBar->Append(fileMenu, "&File");
    menuBar->Append(demoMenu, "&Demo");
    menuBar->Append(helpMenu, "&Help");
    SetMenuBar(menuBar);

    // ---- Status bar -------------------------------------------------------
    CreateStatusBar(2);
    SetStatusText("Ready", 0);
    SetStatusText(OsType() + " / " + BuildType(), 1);

    // ---- Client area ------------------------------------------------------
    auto* panel = new wxPanel(this);

    m_nameInput = new wxTextCtrl(panel, wxID_ANY, "World",
                                 wxDefaultPosition, wxDefaultSize,
                                 wxTE_PROCESS_ENTER);
    auto* greetButton = new wxButton(panel, ID_Greet, "&Greet");
    auto* clearButton = new wxButton(panel, wxID_CLEAR, "C&lear");

    m_log = new wxTextCtrl(panel, wxID_ANY, wxEmptyString,
                           wxDefaultPosition, wxDefaultSize,
                           wxTE_MULTILINE | wxTE_READONLY);

    auto* inputRow = new wxBoxSizer(wxHORIZONTAL);
    inputRow->Add(new wxStaticText(panel, wxID_ANY, "Name:"),
                  wxSizerFlags().CenterVertical().Border(wxRIGHT));
    inputRow->Add(m_nameInput, wxSizerFlags(1).CenterVertical().Border(wxRIGHT));
    inputRow->Add(greetButton, wxSizerFlags().CenterVertical().Border(wxRIGHT));
    inputRow->Add(clearButton, wxSizerFlags().CenterVertical());

    auto* mainSizer = new wxBoxSizer(wxVERTICAL);
    mainSizer->Add(inputRow, wxSizerFlags().Expand().Border(wxALL));
    mainSizer->Add(m_log, wxSizerFlags(1).Expand().Border(wxLEFT | wxRIGHT | wxBOTTOM));
    panel->SetSizer(mainSizer);

    // ---- Event bindings ---------------------------------------------------
    // Menu items and buttons share IDs, so one Bind serves both.
    Bind(wxEVT_MENU,   &MainFrame::OnGreet, this, ID_Greet);
    Bind(wxEVT_BUTTON, &MainFrame::OnGreet, this, ID_Greet);
    Bind(wxEVT_MENU,   &MainFrame::OnClear, this, wxID_CLEAR);
    Bind(wxEVT_BUTTON, &MainFrame::OnClear, this, wxID_CLEAR);
    Bind(wxEVT_MENU,   &MainFrame::OnKnobDemo, this, ID_KnobDemo);
    Bind(wxEVT_MENU,   &MainFrame::OnAbout, this, wxID_ABOUT);
    Bind(wxEVT_MENU,   &MainFrame::OnExit,  this, wxID_EXIT);
    m_nameInput->Bind(wxEVT_TEXT_ENTER, &MainFrame::OnGreet, this);

    SetMinSize(wxSize(400, 250));
    Centre();
    m_nameInput->SetFocus();
}

void MainFrame::OnGreet(wxCommandEvent&)
{
    wxString name = m_nameInput->GetValue().Strip(wxString::both);
    if (name.empty())
        name = "stranger";

    m_log->AppendText(wxString::Format("[%s] Hello, %s!\n",
                                       wxDateTime::Now().FormatISOTime(), name));
    SetStatusText("Greeted " + name, 0);
}

void MainFrame::OnClear(wxCommandEvent&)
{
    m_log->Clear();
    SetStatusText("Log cleared", 0);
}

void MainFrame::OnKnobDemo(wxCommandEvent&)
{
    KnobDemoDialog dlg(this);
    dlg.ShowModal();

    m_log->AppendText(wxString::Format("[%s] Knob demo closed: volume = %d, balance = %+d\n",
                                       wxDateTime::Now().FormatISOTime(),
                                       dlg.GetVolume(), dlg.GetBalance()));
    SetStatusText("Knob demo closed", 0);
}

void MainFrame::OnAbout(wxCommandEvent&)
{
    wxMessageBox(wxString::Format("wxWidgets GUI Example %s\n\n"
                                  "Build: %s (%s)\n%s",
                                  APP_VERSION, BuildType(), OsType(),
                                  wxVERSION_STRING),
                 "About", wxOK | wxICON_INFORMATION, this);
}

void MainFrame::OnExit(wxCommandEvent&)
{
    Close(true);
}
