// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "gamepad/GamepadKeys.h"

#include <memory>
#include <vector>

namespace Gamepad {

struct PadEvent {
    Button button = Button::South;
    bool pressed = false;
};

// The connected game controllers, read through the platform's pad library. Polled from the GUI thread.
class PadSource {
   public:
    PadSource();
    ~PadSource();
    PadSource(const PadSource&) = delete;
    PadSource& operator=(const PadSource&) = delete;

    bool available() const;
    // Button edges since the last poll, in order; the strongest left stick is left in stickX and stickY.
    void poll(std::vector<PadEvent>& events, int& stickX, int& stickY);

   private:
    struct State;
    std::unique_ptr<State> m_state;
};

}  // namespace Gamepad
