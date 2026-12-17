#pragma once

#include <wx/control.h>

// ---------------------------------------------------------------------------
// KnobCtrl - a custom rotary knob control.
//
// Shows how to write an owner-drawn wxControl:
//   * two-step construction (default ctor + Create), like the wx controls
//   * painting with wxAutoBufferedPaintDC + wxGraphicsContext (anti-aliased)
//   * mouse (drag, wheel) and keyboard input, focus handling
//   * a custom event (EVT_KNOB_CHANGED) sent when the user changes the value
//   * a best size, so it works with sizers
//
// Input:  drag with the left mouse button, mouse wheel,
//         arrow keys (+/-1), PageUp/PageDown (+/-10%), Home/End (min/max).
// ---------------------------------------------------------------------------

// Sent when the user changes the value. event.GetInt() is the new value.
// Not sent by SetValue(), the same as the standard wx controls.
wxDECLARE_EVENT(EVT_KNOB_CHANGED, wxCommandEvent);

class KnobCtrl : public wxControl
{
public:
    KnobCtrl() = default;

    KnobCtrl(wxWindow* parent, wxWindowID id,
             int value = 0, int minValue = 0, int maxValue = 100,
             const wxPoint& pos = wxDefaultPosition,
             const wxSize& size = wxDefaultSize,
             long style = wxBORDER_NONE,
             const wxString& name = "knob");

    bool Create(wxWindow* parent, wxWindowID id,
                int value = 0, int minValue = 0, int maxValue = 100,
                const wxPoint& pos = wxDefaultPosition,
                const wxSize& size = wxDefaultSize,
                long style = wxBORDER_NONE,
                const wxString& name = "knob");

    int  GetValue() const { return m_value; }
    void SetValue(int value);

    int  GetMin() const { return m_min; }
    int  GetMax() const { return m_max; }
    void SetRange(int minValue, int maxValue);

    // Optional text drawn below the value, e.g. a unit like "%".
    void SetUnit(const wxString& unit);

    bool AcceptsFocus() const override { return IsEnabled(); }
    bool Enable(bool enable = true) override;

protected:
    wxSize DoGetBestClientSize() const override;

private:
    void OnPaint(wxPaintEvent& event);
    void OnLeftDown(wxMouseEvent& event);
    void OnLeftUp(wxMouseEvent& event);
    void OnMotion(wxMouseEvent& event);
    void OnWheel(wxMouseEvent& event);
    void OnKeyDown(wxKeyEvent& event);
    void OnCaptureLost(wxMouseCaptureLostEvent& event);
    void OnFocusChange(wxFocusEvent& event);

    int  ValueFromPoint(const wxPoint& pt) const;
    void ChangeValueByUser(int value);   // clamps, refreshes, sends the event
    int  Clamp(int value) const;

    int      m_value = 0;
    int      m_min   = 0;
    int      m_max   = 100;
    wxString m_unit;
    bool     m_dragging = false;
};
