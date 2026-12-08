// SPDX-License-Identifier: GPL-3.0-only
#include "gamepad/PadSource.h"

#include <QDebug>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_version.h>

#include <algorithm>
#include <cstdlib>
#include <map>
#include <optional>

namespace Gamepad {

namespace {

std::optional<Button> buttonOf(Uint8 sdlButton)
{
    switch (sdlButton) {
        case SDL_GAMEPAD_BUTTON_SOUTH:
            return Button::South;
        case SDL_GAMEPAD_BUTTON_EAST:
            return Button::East;
        case SDL_GAMEPAD_BUTTON_WEST:
            return Button::West;
        case SDL_GAMEPAD_BUTTON_NORTH:
            return Button::North;
        case SDL_GAMEPAD_BUTTON_BACK:
            return Button::Back;
        case SDL_GAMEPAD_BUTTON_START:
            return Button::Start;
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
            return Button::LeftShoulder;
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
            return Button::RightShoulder;
        case SDL_GAMEPAD_BUTTON_DPAD_UP:
            return Button::DpadUp;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
            return Button::DpadDown;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            return Button::DpadLeft;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            return Button::DpadRight;
        default:
            return std::nullopt;
    }
}

struct Stick {
    int x = 0;
    int y = 0;
};

}  // namespace

struct PadSource::State {
    bool initialized = false;
    std::map<SDL_JoystickID, SDL_Gamepad*> pads;
    std::map<SDL_JoystickID, Stick> sticks;
};

PadSource::PadSource() : m_state(std::make_unique<State>())
{
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    // SDL would otherwise turn SIGTERM and SIGINT into a quit event nobody reads, and Prism would no longer stop on them.
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
    m_state->initialized = SDL_Init(SDL_INIT_GAMEPAD);
    if (!m_state->initialized) {
        qWarning() << "Gamepad: SDL gamepad init failed:" << SDL_GetError();
        return;
    }
    qInfo() << "Gamepad: SDL" << SDL_GetVersion() << "gamepad input ready";
}

PadSource::~PadSource()
{
    for (const auto& [id, pad] : m_state->pads) {
        SDL_CloseGamepad(pad);
    }
    if (m_state->initialized) {
        SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
    }
}

bool PadSource::available() const
{
    return m_state->initialized;
}

void PadSource::poll(std::vector<PadEvent>& events, int& stickX, int& stickY)
{
    events.clear();
    if (!m_state->initialized) {
        stickX = 0;
        stickY = 0;
        return;
    }
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_EVENT_GAMEPAD_ADDED: {
                const SDL_JoystickID id = event.gdevice.which;
                if (!m_state->pads.contains(id)) {
                    if (SDL_Gamepad* pad = SDL_OpenGamepad(id)) {
                        m_state->pads[id] = pad;
                        qInfo() << "Gamepad: connected" << SDL_GetGamepadName(pad);
                    }
                }
                break;
            }
            case SDL_EVENT_GAMEPAD_REMOVED: {
                const SDL_JoystickID id = event.gdevice.which;
                if (const auto it = m_state->pads.find(id); it != m_state->pads.end()) {
                    SDL_CloseGamepad(it->second);
                    m_state->pads.erase(it);
                }
                m_state->sticks.erase(id);
                break;
            }
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            case SDL_EVENT_GAMEPAD_BUTTON_UP:
                if (auto button = buttonOf(event.gbutton.button)) {
                    events.push_back({ .button = *button, .pressed = event.gbutton.down });
                }
                break;
            case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
                auto& stick = m_state->sticks[event.gaxis.which];
                if (event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX) {
                    stick.x = event.gaxis.value;
                } else if (event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY) {
                    stick.y = event.gaxis.value;
                }
                break;
            }
            default:
                break;
        }
    }
    stickX = 0;
    stickY = 0;
    int strongest = 0;
    for (const auto& [id, stick] : m_state->sticks) {
        const int magnitude = std::max(std::abs(stick.x), std::abs(stick.y));
        if (magnitude > strongest) {
            strongest = magnitude;
            stickX = stick.x;
            stickY = stick.y;
        }
    }
}

}  // namespace Gamepad
