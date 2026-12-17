#include "KnobDemoDialog.h"
#include "controls/KnobCtrl.h"

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/statbox.h>
#include <wx/stattext.h>

KnobDemoDialog::KnobDemoDialog(wxWindow* parent)
    : wxDialog(parent, wxID_ANY, "Custom Control Demo - KnobCtrl",
               wxDefaultPosition, wxDefaultSize,
               wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER)
{
    auto* hint = new wxStaticText(this, wxID_ANY,
        "Drag a knob with the mouse, use the mouse wheel, or focus it\n"
        "(click or Tab) and use the arrow keys, PageUp/PageDown, Home/End.");

    // ---- The custom controls ---------------------------------------------
    auto* knobBox = new wxStaticBoxSizer(wxHORIZONTAL, this, "KnobCtrl");
    wxWindow* box = knobBox->GetStaticBox();

    m_volume = new KnobCtrl(box, wxID_ANY, 40, 0, 100);
    m_volume->SetUnit("%");

    m_balance = new KnobCtrl(box, wxID_ANY, 0, -50, 50);
    m_balance->SetUnit("L / R");

    auto* volCol = new wxBoxSizer(wxVERTICAL);
    volCol->Add(m_volume, wxSizerFlags(1).Expand());
    volCol->Add(new wxStaticText(box, wxID_ANY, "Volume (0..100)"),
                wxSizerFlags().CenterHorizontal());

    auto* balCol = new wxBoxSizer(wxVERTICAL);
    balCol->Add(m_balance, wxSizerFlags(1).Expand());
    balCol->Add(new wxStaticText(box, wxID_ANY, "Balance (-50..50)"),
                wxSizerFlags().CenterHorizontal());

    knobBox->Add(volCol, wxSizerFlags(1).Expand().Border());
    knobBox->Add(balCol, wxSizerFlags(1).Expand().Border());

    // ---- Standard controls interacting with the knobs --------------------
    m_slider = new wxSlider(this, wxID_ANY, m_volume->GetValue(), 0, 100);
    auto* enableBox = new wxCheckBox(this, wxID_ANY, "&Enable knobs");
    enableBox->SetValue(true);
    m_info = new wxStaticText(this, wxID_ANY, wxEmptyString);

    auto* sliderRow = new wxBoxSizer(wxHORIZONTAL);
    sliderRow->Add(new wxStaticText(this, wxID_ANY, "Volume slider:"),
                   wxSizerFlags().CenterVertical().Border(wxRIGHT));
    sliderRow->Add(m_slider, wxSizerFlags(1).CenterVertical());

    // ---- Layout ------------------------------------------------------------
    auto* main = new wxBoxSizer(wxVERTICAL);
    main->Add(hint,      wxSizerFlags().Border());
    main->Add(knobBox,   wxSizerFlags(1).Expand().Border());
    main->Add(sliderRow, wxSizerFlags().Expand().Border());
    main->Add(enableBox, wxSizerFlags().Border());
    main->Add(m_info,    wxSizerFlags().Border());
    main->Add(CreateSeparatedButtonSizer(wxOK), wxSizerFlags().Expand().Border());
    SetSizerAndFit(main);

    // ---- Events ------------------------------------------------------------
    // The knob sends EVT_KNOB_CHANGED; bind it like any other wx event.
    m_volume->Bind(EVT_KNOB_CHANGED, [this](wxCommandEvent& e) {
        m_slider->SetValue(e.GetInt());
        UpdateInfo();
    });
    m_balance->Bind(EVT_KNOB_CHANGED, [this](wxCommandEvent&) { UpdateInfo(); });

    // Slider -> knob: SetValue() does not send EVT_KNOB_CHANGED (no loops).
    m_slider->Bind(wxEVT_SLIDER, [this](wxCommandEvent& e) {
        m_volume->SetValue(e.GetInt());
        UpdateInfo();
    });

    enableBox->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent& e) {
        m_volume->Enable(e.IsChecked());
        m_balance->Enable(e.IsChecked());
    });

    UpdateInfo();
    CentreOnParent();
}

int KnobDemoDialog::GetVolume() const  { return m_volume->GetValue(); }
int KnobDemoDialog::GetBalance() const { return m_balance->GetValue(); }

void KnobDemoDialog::UpdateInfo()
{
    m_info->SetLabel(wxString::Format("Volume = %d %%,  Balance = %+d",
                                      GetVolume(), GetBalance()));
}
