#pragma once

// Android UI events are queued here; only the GL thread touches ImGui.
// Touch scroll uses pixels, independently of wheel sensitivity or frame rate.
#include "../ImGui/imgui.h"
#include "../ImGui/imgui_internal.h"
#include <cmath>
#include <deque>
#include <mutex>

namespace ZukeInput {

enum TouchAction { DOWN = 0, UP = 1, MOVE = 2, CANCEL = 3, POINTER_DOWN = 5, POINTER_UP = 6 };
enum class Kind { Button, Position, Wheel, Touch };
struct Event {
    Kind kind;
    float x = 0, y = 0, horizontal = 0, vertical = 0, slop = 8;
    int action = 0, fingers = 1;
    bool down = false;
};
struct Bounds { int x = 0, y = 0, w = 0, h = 0; };

class Input {
    enum class Gesture { Idle, Pending, Drag, Scroll };
    std::mutex mutex_;
    std::deque<Event> events_;
    bool enabled_ = false;
    Bounds bounds_;
    Gesture gesture_ = Gesture::Idle;
    ImVec2 origin_, previous_, anchor_;
    ImGuiID target_ = 0;
    float slop_ = 8, scrollY_ = 0;

    static bool Descendant(ImGuiWindow* window, ImGuiWindow* ancestor) {
        for (ImGuiWindow* w = window; w; w = w->ParentWindow)
            if (w == ancestor) return true;
        return false;
    }

    static bool AllowedByPopup(ImGuiWindow* window) {
        const ImGuiContext& g = *GImGui;
        for (int i = g.OpenPopupStack.Size - 1; i >= 0; --i) {
            ImGuiWindow* popup = g.OpenPopupStack[i].Window;
            if (popup && popup->Active) return Descendant(window, popup);
        }
        return true;
    }

    static ImGuiWindow* ScrollWindow(const ImVec2& pos) {
        ImGuiContext& g = *GImGui;
        for (int i = g.Windows.Size - 1; i >= 0; --i) {
            ImGuiWindow* w = g.Windows[i];
            if (!w->Active || w->Hidden || (w->Flags & ImGuiWindowFlags_NoMouseInputs)
                || !w->OuterRectClipped.Contains(pos)) continue;
            if (!AllowedByPopup(w)) return nullptr;
            // Keep title-bar, resize and scrollbar drags as normal pointer input.
            if (!w->InnerRect.Contains(pos)) return nullptr;
            while (w) {
                if (!(w->Flags & (ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoMouseInputs))
                    && w->ScrollMax.y > 0) return w;
                if (!(w->Flags & ImGuiWindowFlags_ChildWindow)) break;
                w = w->ParentWindow;
            }
            // A window in front must never scroll a window behind it.
            return nullptr;
        }
        return nullptr;
    }

    ImGuiWindow* Target() const {
        ImGuiWindow* w = target_ ? ImGui::FindWindowByID(target_) : nullptr;
        return w && w->Active && !w->Hidden && AllowedByPopup(w) ? w : nullptr;
    }

    static void CancelPress() {
        ImGui::ClearActiveID();
        GImGui->MovingWindow = nullptr;
        ImGui::GetIO().AddMouseButtonEvent(0, false);
    }

    void ResetGesture() {
        gesture_ = Gesture::Idle;
        target_ = 0;
    }

    void StartScroll() {
        CancelPress();
        gesture_ = Gesture::Scroll;
        if (ImGuiWindow* w = Target()) scrollY_ = w->Scroll.y;
        // Keep hit testing anchored on the original panel throughout the drag.
        ImGui::GetIO().AddMousePosEvent(anchor_.x, anchor_.y);
    }

    void ScrollBy(float delta) {
        if (ImGuiWindow* w = Target()) {
            scrollY_ = ImClamp(scrollY_ - delta, 0.0f, w->ScrollMax.y);
            ImGui::SetScrollY(w, scrollY_);
        }
    }

    void MoveTouch(float x, float y) {
        if (gesture_ == Gesture::Idle) return;
        if (gesture_ == Gesture::Pending) {
            const float dx = x - origin_.x, dy = y - origin_.y;
            if (std::fabs(dy) > slop_ && std::fabs(dy) >= std::fabs(dx)) {
                StartScroll();
                // Absorb the recognition threshold rather than jumping at takeover.
                ScrollBy(dy - (dy > 0 ? slop_ : -slop_));
            }
            // A page swipe may start slightly sideways. Only a control that
            // explicitly owns the gesture (slider/editor) locks it as a drag.
        } else if (gesture_ == Gesture::Scroll) {
            ScrollBy(y - previous_.y);
        }
        if (gesture_ != Gesture::Scroll) ImGui::GetIO().AddMousePosEvent(x, y);
        previous_ = ImVec2(x, y);
    }

    void Touch(const Event& e) {
        ImGuiIO& io = ImGui::GetIO();
        switch (e.action) {
        case DOWN: {
            CancelPress();
            origin_ = previous_ = anchor_ = ImVec2(e.x, e.y);
            slop_ = ImMax(1.0f, e.slop);
            ImGuiWindow* w = ScrollWindow(origin_);
            target_ = w ? w->ID : 0;
            gesture_ = w ? Gesture::Pending : Gesture::Drag;
            io.AddMousePosEvent(e.x, e.y);
            io.AddMouseButtonEvent(0, true);
            break;
        }
        case MOVE:
            MoveTouch(e.x, e.y);
            break;
        case POINTER_DOWN:
        case POINTER_UP:
            if (gesture_ != Gesture::Idle) {
                if (e.fingers >= 2 && gesture_ != Gesture::Scroll) StartScroll();
                // A lifted/replaced pointer starts a new baseline, never a click.
                previous_ = ImVec2(e.x, e.y);
            }
            break;
        case UP:
            if (gesture_ == Gesture::Idle) break;
            MoveTouch(e.x, e.y);
            if (gesture_ == Gesture::Scroll) CancelPress();
            else io.AddMouseButtonEvent(0, false);
            ResetGesture();
            break;
        case CANCEL:
            CancelPress();
            ResetGesture();
            break;
        }
    }

public:
    // Called on the GL thread at context creation/destruction.
    void SetEnabled(bool enabled) {
        std::lock_guard<std::mutex> lock(mutex_);
        enabled_ = enabled;
        events_.clear();
        bounds_ = Bounds();
        ResetGesture();
    }

    // Safe before init, during shutdown and when Android reports cancellation.
    void Enqueue(const Event& e) {
        if (!std::isfinite(e.x) || !std::isfinite(e.y) || !std::isfinite(e.horizontal)
            || !std::isfinite(e.vertical) || !std::isfinite(e.slop)) return;
        std::lock_guard<std::mutex> lock(mutex_);
        if (!enabled_) return;
        if (events_.size() >= 4096) {
            events_.clear();
            Event cancel{Kind::Touch};
            cancel.action = CANCEL;
            events_.push_back(cancel);
            return;
        }
        events_.push_back(e);
    }

    void PublishBounds(int x, int y, int w, int h) {
        std::lock_guard<std::mutex> lock(mutex_);
        bounds_ = Bounds{x, y, w, h};
    }
    Bounds ReadBounds() {
        std::lock_guard<std::mutex> lock(mutex_);
        return bounds_;
    }

    // Call just before ImGui::NewFrame(). Keep a press/release/pointer transition
    // on its own frame so widgets can claim sliders before a queued fast MOVE.
    void BeginFrame() {
        for (int i = 0; i < 256; ++i) {
            Event e{Kind::Position};
            {
                std::lock_guard<std::mutex> lock(mutex_);
                if (!enabled_ || events_.empty()) break;
                e = events_.front();
                events_.pop_front();
            }
            ImGuiIO& io = ImGui::GetIO();
            if (e.kind == Kind::Touch) {
                Touch(e);
                if (e.action != MOVE) break;
            } else if (e.kind == Kind::Button) {
                ResetGesture();
                io.AddMousePosEvent(e.x, e.y);
                io.AddMouseButtonEvent(0, e.down);
                break;
            } else if (e.kind == Kind::Position) {
                io.AddMousePosEvent(e.x, e.y);
            } else if (e.kind == Kind::Wheel) {
                if (e.action != 1) io.AddMousePosEvent(e.x, e.y);
                io.AddMouseWheelEvent(e.horizontal, e.vertical);
            }
        }
    }

    // Call after widgets are drawn. Stock ImGui sliders, drags and text editors
    // claim navigation directions; normal buttons/checkboxes do not.
    void EndFrame() {
        // ImGui also reserves all navigation keys for the implicit window-move
        // ID after a press on text/background, even on a NoMove page. That ID
        // must not take ownership away from direct one-finger page scrolling.
        const ImGuiWindow* activeWindow = GImGui->ActiveIdWindow;
        const bool windowMove = activeWindow && GImGui->ActiveId == activeWindow->MoveId;
        if (gesture_ == Gesture::Pending && GImGui->ActiveId
            && GImGui->ActiveIdSource == ImGuiInputSource_Mouse
            && !windowMove && GImGui->ActiveIdUsingNavDirMask != 0) gesture_ = Gesture::Drag;
    }
    // Custom sliders using ButtonBehavior need the same explicit ownership.
    void KeepActiveDrag(ImGuiID id) {
        if (gesture_ == Gesture::Pending && ImGui::GetActiveID() == id)
            gesture_ = Gesture::Drag;
    }
};

inline Input& System() { static Input input; return input; }

} // namespace ZukeInput
