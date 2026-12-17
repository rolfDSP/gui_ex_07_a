#include "KnobCtrl.h"

#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <wx/settings.h>

#include <algorithm>
#include <cmath>
#include <memory>

wxDEFINE_EVENT(EVT_KNOB_CHANGED, wxCommandEvent);

namespace
{
    // The scale starts at the lower left (135 deg) and runs 270 deg clockwise
    // to the lower right. In screen coordinates (y points down) a larger
    // angle is clockwise.
    constexpr double kStartDeg = 135.0;
    constexpr double kSweepDeg = 270.0;
    constexpr double kPi       = 3.14159265358979323846;

    double DegToRad(double deg) { return deg * kPi / 180.0; }
}

KnobCtrl::KnobCtrl(wxWindow* parent, wxWindowID id,
                   int value, int minValue, int maxValue,
                   const wxPoint& pos, const wxSize& size,
                   long style, const wxString& name)
{
    Create(parent, id, value, minValue, maxValue, pos, size, style, name);
}

bool KnobCtrl::Create(wxWindow* parent, wxWindowID id,
                      int value, int minValue, int maxValue,
                      const wxPoint& pos, const wxSize& size,
                      long style, const wxString& name)
{
    // Needed for wxAutoBufferedPaintDC: we paint the whole background ourselves.
    SetBackgroundStyle(wxBG_STYLE_PAINT);

    if (!wxControl::Create(parent, id, pos, size, style | wxWANTS_CHARS,
                           wxDefaultValidator, name))
        return false;

    m_min   = std::min(minValue, maxValue);
    m_max   = std::max(minValue, maxValue);
    m_value = Clamp(value);

    Bind(wxEVT_PAINT,              &KnobCtrl::OnPaint,       this);
    Bind(wxEVT_LEFT_DOWN,          &KnobCtrl::OnLeftDown,    this);
    Bind(wxEVT_LEFT_UP,            &KnobCtrl::OnLeftUp,      this);
    Bind(wxEVT_MOTION,             &KnobCtrl::OnMotion,      this);
    Bind(wxEVT_MOUSEWHEEL,         &KnobCtrl::OnWheel,       this);
    Bind(wxEVT_KEY_DOWN,           &KnobCtrl::OnKeyDown,     this);
    Bind(wxEVT_MOUSE_CAPTURE_LOST, &KnobCtrl::OnCaptureLost, this);
    Bind(wxEVT_SET_FOCUS,          &KnobCtrl::OnFocusChange, this);
    Bind(wxEVT_KILL_FOCUS,         &KnobCtrl::OnFocusChange, this);
    Bind(wxEVT_SIZE, [this](wxSizeEvent& e) { Refresh(); e.Skip(); });

    SetInitialSize(size);   // uses DoGetBestClientSize() for default parts
    return true;
}

// ---------------------------------------------------------------------------
// Public API
// ---------------------------------------------------------------------------

void KnobCtrl::SetValue(int value)
{
    value = Clamp(value);
    if (value != m_value)
    {
        m_value = value;
        Refresh();
    }
}

void KnobCtrl::SetRange(int minValue, int maxValue)
{
    m_min   = std::min(minValue, maxValue);
    m_max   = std::max(minValue, maxValue);
    m_value = Clamp(m_value);
    Refresh();
}

void KnobCtrl::SetUnit(const wxString& unit)
{
    m_unit = unit;
    Refresh();
}

bool KnobCtrl::Enable(bool enable)
{
    if (!wxControl::Enable(enable))
        return false;
    Refresh();
    return true;
}

wxSize KnobCtrl::DoGetBestClientSize() const
{
    return FromDIP(wxSize(110, 110));
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

int KnobCtrl::Clamp(int value) const
{
    return std::clamp(value, m_min, m_max);
}

int KnobCtrl::ValueFromPoint(const wxPoint& pt) const
{
    const wxSize sz = GetClientSize();
    const double dx = pt.x - sz.x / 2.0;
    const double dy = pt.y - sz.y / 2.0;

    double rel = std::atan2(dy, dx) * 180.0 / kPi - kStartDeg;
    rel = std::fmod(rel + 720.0, 360.0);          // 0 .. 360

    if (rel > kSweepDeg)                          // in the dead zone at the bottom:
        rel = (rel > kSweepDeg + (360.0 - kSweepDeg) / 2) ? 0.0 : kSweepDeg;

    return m_min + static_cast<int>(std::lround(rel / kSweepDeg * (m_max - m_min)));
}

void KnobCtrl::ChangeValueByUser(int value)
{
    value = Clamp(value);
    if (value == m_value)
        return;

    m_value = value;
    Refresh();

    wxCommandEvent event(EVT_KNOB_CHANGED, GetId());
    event.SetEventObject(this);
    event.SetInt(m_value);
    ProcessWindowEvent(event);
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------

void KnobCtrl::OnPaint(wxPaintEvent&)
{
    wxAutoBufferedPaintDC dc(this);
    dc.SetBackground(wxBrush(GetParent()->GetBackgroundColour()));
    dc.Clear();

    std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
    if (!gc)
        return;

    const wxSize sz     = GetClientSize();
    const double cx     = sz.x / 2.0;
    const double cy     = sz.y / 2.0;
    const double stroke = FromDIP(8);
    const double radius = std::min(sz.x, sz.y) / 2.0 - stroke;
    if (radius <= stroke)
        return;

    const bool enabled = IsEnabled();
    const wxColour trackCol = wxSystemSettings::GetColour(wxSYS_COLOUR_BTNSHADOW);
    const wxColour valueCol = enabled
        ? wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT)
        : wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT);
    const wxColour textCol  = enabled
        ? GetForegroundColour()
        : wxSystemSettings::GetColour(wxSYS_COLOUR_GRAYTEXT);

    const double fraction = (m_max > m_min)
        ? double(m_value - m_min) / double(m_max - m_min) : 0.0;
    const double startRad = DegToRad(kStartDeg);
    const double valueRad = DegToRad(kStartDeg + fraction * kSweepDeg);
    const double endRad   = DegToRad(kStartDeg + kSweepDeg);

    // Background track
    gc->SetPen(gc->CreatePen(wxGraphicsPenInfo(trackCol, stroke).Cap(wxCAP_ROUND)));
    wxGraphicsPath track = gc->CreatePath();
    track.AddArc(cx, cy, radius, startRad, endRad, true);
    gc->StrokePath(track);

    // Value arc
    if (fraction > 0.0)
    {
        gc->SetPen(gc->CreatePen(wxGraphicsPenInfo(valueCol, stroke).Cap(wxCAP_ROUND)));
        wxGraphicsPath arc = gc->CreatePath();
        arc.AddArc(cx, cy, radius, startRad, valueRad, true);
        gc->StrokePath(arc);
    }

    // Pointer from the inner circle towards the current value
    const double inner = radius - stroke * 1.5;
    gc->SetPen(gc->CreatePen(wxGraphicsPenInfo(textCol, FromDIP(3)).Cap(wxCAP_ROUND)));
    gc->StrokeLine(cx + std::cos(valueRad) * inner * 0.55, cy + std::sin(valueRad) * inner * 0.55,
                   cx + std::cos(valueRad) * inner,        cy + std::sin(valueRad) * inner);

    // Value text in the centre, unit below it
    wxFont font = GetFont();
    font.SetPointSize(font.GetPointSize() + 4);
    font.MakeBold();
    gc->SetFont(font, textCol);
    const wxString text = wxString::Format("%d", m_value);
    double tw, th;
    gc->GetTextExtent(text, &tw, &th);
    gc->DrawText(text, cx - tw / 2, cy - th / 2);

    if (!m_unit.empty())
    {
        gc->SetFont(GetFont(), textCol);
        double uw, uh;
        gc->GetTextExtent(m_unit, &uw, &uh);
        gc->DrawText(m_unit, cx - uw / 2, cy + th / 2);
    }

    // Focus indicator: a thin dotted circle
    if (HasFocus())
    {
        wxGraphicsPenInfo focusPen(textCol, 1);
        focusPen.Style(wxPENSTYLE_DOT);
        gc->SetPen(gc->CreatePen(focusPen));
        gc->SetBrush(*wxTRANSPARENT_BRUSH);
        const double r = radius + stroke * 0.9;
        gc->DrawEllipse(cx - r, cy - r, 2 * r, 2 * r);
    }
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

void KnobCtrl::OnLeftDown(wxMouseEvent& event)
{
    SetFocus();
    m_dragging = true;
    if (!HasCapture())
        CaptureMouse();
    ChangeValueByUser(ValueFromPoint(event.GetPosition()));
}

void KnobCtrl::OnMotion(wxMouseEvent& event)
{
    if (m_dragging && event.LeftIsDown())
        ChangeValueByUser(ValueFromPoint(event.GetPosition()));
}

void KnobCtrl::OnLeftUp(wxMouseEvent&)
{
    m_dragging = false;
    if (HasCapture())
        ReleaseMouse();
}

void KnobCtrl::OnCaptureLost(wxMouseCaptureLostEvent&)
{
    m_dragging = false;
}

void KnobCtrl::OnWheel(wxMouseEvent& event)
{
    const int steps = event.GetWheelRotation() / std::max(1, event.GetWheelDelta());
    ChangeValueByUser(m_value + steps);
}

void KnobCtrl::OnKeyDown(wxKeyEvent& event)
{
    const int page = std::max(1, (m_max - m_min) / 10);

    switch (event.GetKeyCode())
    {
        case WXK_UP:    case WXK_RIGHT: ChangeValueByUser(m_value + 1);    break;
        case WXK_DOWN:  case WXK_LEFT:  ChangeValueByUser(m_value - 1);    break;
        case WXK_PAGEUP:                ChangeValueByUser(m_value + page); break;
        case WXK_PAGEDOWN:              ChangeValueByUser(m_value - page); break;
        case WXK_HOME:                  ChangeValueByUser(m_min);          break;
        case WXK_END:                   ChangeValueByUser(m_max);          break;
        case WXK_TAB:
            // We asked for wxWANTS_CHARS, so pass Tab on for focus navigation.
            Navigate(event.ShiftDown() ? wxNavigationKeyEvent::IsBackward
                                       : wxNavigationKeyEvent::IsForward);
            break;
        default:
            event.Skip();
    }
}

void KnobCtrl::OnFocusChange(wxFocusEvent& event)
{
    Refresh();      // redraw the focus indicator
    event.Skip();
}
