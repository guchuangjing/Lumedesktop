#pragma once
#include "core/dock/dock_model.h"
#include "platform/windows/display_monitors.h"
#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

namespace lume::platform::windows {
class DockSummonEdge {
public:
    // A reserved strip (usually the Windows taskbar) keeps its whole hit
    // area. On that side the trigger is a narrow band in the work area.
    static bool Occupied(const DisplayMonitor& screen, dock::Edge edge) {
        if (IsRectEmpty(&screen.work)) return false;
        switch (edge) {
        case dock::Edge::Bottom: return screen.work.bottom < screen.bounds.bottom;
        case dock::Edge::Top: return screen.work.top > screen.bounds.top;
        case dock::Edge::Left: return screen.work.left > screen.bounds.left;
        case dock::Edge::Right: return screen.work.right < screen.bounds.right;
        }
        return false;
    }

    static bool AtEdge(POINT point, const DisplayMonitor& screen, dock::Edge edge) {
        const bool occupied = Occupied(screen, edge);
        const auto& bounds = occupied ? screen.work : screen.bounds;
        const LONG depth = occupied ? 4 : 1;
        if (!PtInRect(&screen.bounds, point) || !PtInRect(&bounds, point)) return false;
        switch (edge) {
        case dock::Edge::Bottom: return bounds.bottom - point.y <= depth;
        case dock::Edge::Top: return point.y - bounds.top < depth;
        case dock::Edge::Left: return point.x - bounds.left < depth;
        case dock::Edge::Right: return bounds.right - point.x <= depth;
        }
        return false;
    }

    void Reset(std::optional<POINT> point, const std::vector<DisplayMonitor>& screens, dock::Edge edge) {
        touching_ = !point || Target(*point, screens, edge).has_value();
    }

    std::optional<std::size_t> Move(POINT point, const std::vector<DisplayMonitor>& screens, dock::Edge edge) {
        const auto target = Target(point, screens, edge);
        const bool entered = target.has_value() && !touching_;
        touching_ = target.has_value();
        return entered ? target : std::nullopt;
    }

private:
    static std::optional<std::size_t> Target(POINT point, const std::vector<DisplayMonitor>& screens, dock::Edge edge) {
        for (std::size_t slot = 0; slot < screens.size(); ++slot)
            if (AtEdge(point, screens[slot], edge)) return slot;
        return std::nullopt;
    }

    bool touching_ = true;
};

// One instance per mouse summon. The trigger is an approach path until
// the pointer reaches the Dock, then leaving sideways counts as a departure.
class DockEdgeDismissal {
public:
    enum class Zone { Trigger, Dock, Interacting, Outside };

    // Only bridge the overlapping span of the two facing sides. The empty
    // space at the corners of their bounding box still counts as outside.
    static bool OverTray(POINT point, RECT bar, RECT tray, dock::Edge edge) {
        if (IsRectEmpty(&tray) || IsRectEmpty(&bar)) return false;
        if (PtInRect(&tray, point)) return true;
        RECT gap{};
        if (dock::Vertical(edge)) {
            gap = {edge == dock::Edge::Left ? bar.right : tray.right, (std::max)(bar.top, tray.top),
                   edge == dock::Edge::Left ? tray.left : bar.left, (std::min)(bar.bottom, tray.bottom)};
        } else {
            gap = {(std::max)(bar.left, tray.left), edge == dock::Edge::Bottom ? tray.bottom : bar.bottom,
                   (std::min)(bar.right, tray.right), edge == dock::Edge::Bottom ? bar.top : tray.top};
        }
        return PtInRect(&gap, point) != FALSE;
    }

    bool ShouldDismiss(Zone zone, ULONGLONG now) {
        if (zone == Zone::Dock) reachedDock_ = true;
        if (zone == Zone::Dock || zone == Zone::Interacting || (zone == Zone::Trigger && !reachedDock_)) {
            dismissAt_ = 0;
            return false;
        }
        if (!dismissAt_) dismissAt_ = now + 250;
        return now >= dismissAt_;
    }

private:
    bool reachedDock_ = false;
    ULONGLONG dismissAt_ = 0;
};
}  // namespace lume::platform::windows
