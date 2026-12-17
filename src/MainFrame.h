#pragma once

#include <wx/wx.h>

class MainFrame : public wxFrame
{
public:
    explicit MainFrame(const wxString& title);

private:
    // Event handlers
    void OnGreet(wxCommandEvent& event);
    void OnClear(wxCommandEvent& event);
    void OnKnobDemo(wxCommandEvent& event);
    void OnAbout(wxCommandEvent& event);
    void OnExit(wxCommandEvent& event);

    wxTextCtrl* m_nameInput = nullptr;
    wxTextCtrl* m_log       = nullptr;
};
