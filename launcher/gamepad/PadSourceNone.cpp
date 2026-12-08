// SPDX-License-Identifier: GPL-3.0-only
#include "gamepad/PadSource.h"

#include <QDebug>

namespace Gamepad {

struct PadSource::State {};

PadSource::PadSource() : m_state(std::make_unique<State>())
{
    qInfo() << "Gamepad: built without SDL3, controller interface takes keyboard input only";
}

PadSource::~PadSource() = default;

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): the SDL build reads its state here
bool PadSource::available() const
{
    return false;
}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): the SDL build reads its state here
void PadSource::poll(std::vector<PadEvent>& events, int& stickX, int& stickY)
{
    events.clear();
    stickX = 0;
    stickY = 0;
}

}  // namespace Gamepad
