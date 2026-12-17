#pragma once

#include <wx/dialog.h>

class KnobCtrl;
class wxSlider;
class wxStaticText;

// Demo dialog for the custom KnobCtrl: two knobs, a slider kept in sync with
// the first knob, and a checkbox that enables/disables the knobs.
class KnobDemoDialog : public wxDialog
{
public:
    explicit KnobDemoDialog(wxWindow* parent);

    int GetVolume() const;
    int GetBalance() const;

private:
    void UpdateInfo();

    KnobCtrl*     m_volume  = nullptr;
    KnobCtrl*     m_balance = nullptr;
    wxSlider*     m_slider  = nullptr;
    wxStaticText* m_info    = nullptr;
};
