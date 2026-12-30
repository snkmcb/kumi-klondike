#pragma once
#include "presentation/table.hpp"
#include <host/gamepad.hpp>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <Xinput.h>

namespace app {
struct Gamepad {
    using Clock = std::chrono::steady_clock;

    void poll(Table& table, HWND window) {
        if (GetForegroundWindow() != window) {
            reset();
            return;
        }
        auto now = Clock::now();
        XINPUT_STATE state{};
        if (slot) {
            if (XInputGetState(*slot, &state) != ERROR_SUCCESS) {
                reset();
                return;
            }
        } else {
            if (now < nextScan) return;
            nextScan = now + std::chrono::seconds(1);
            for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
                if (XInputGetState(i, &state) == ERROR_SUCCESS) {
                    slot = i;
                    break;
                }
            }
            if (!slot) return;
        }
        update(table, state.Gamepad, std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()));
    }

    void reset() {
        slot.reset();
        navigator = {};
        previous.reset();
    }

    void update(Table& table, const XINPUT_GAMEPAD& pad, std::chrono::microseconds now) {
        using namespace kumihimo;
        auto buttons = pad.wButtons;
        gamepad::Sample sample{0, pad.sThumbLX, pad.sThumbLY};
        if (buttons & XINPUT_GAMEPAD_DPAD_LEFT) sample.buttons |= gamepad::dpad_left;
        if (buttons & XINPUT_GAMEPAD_DPAD_RIGHT) sample.buttons |= gamepad::dpad_right;
        if (buttons & XINPUT_GAMEPAD_DPAD_UP) sample.buttons |= gamepad::dpad_up;
        if (buttons & XINPUT_GAMEPAD_DPAD_DOWN) sample.buttons |= gamepad::dpad_down;
        if (buttons & XINPUT_GAMEPAD_A) sample.buttons |= gamepad::accept;
        if (buttons & XINPUT_GAMEPAD_B) sample.buttons |= gamepad::back;
        auto events = navigator.update(sample, now);
        auto pressed = buttons & ~previous.value_or(buttons);
        previous = buttons;
        if (!table.stopped && !table.game.board().won()) {
            if (pressed & XINPUT_GAMEPAD_LEFT_SHOULDER) return table.context();
            if (pressed & XINPUT_GAMEPAD_X) return table.act(Action::undo);
            if (pressed & XINPUT_GAMEPAD_Y) return table.act(Action::deal);
            if (pressed & XINPUT_GAMEPAD_RIGHT_SHOULDER) return table.act(Action::hint);
        }
        for (const auto& event : events) {
            auto send = [&](Key key) { table.key(key, CommandSource::gamepad); };
            if (auto nav = std::get_if<Navigate>(&event.data)) {
                switch (nav->direction) {
                    case Direction::left:
                        send(Key::left);
                        break;
                    case Direction::right:
                        send(Key::right);
                        break;
                    case Direction::up:
                        send(Key::up);
                        break;
                    case Direction::down:
                        send(Key::down);
                        break;
                }
            } else if (std::holds_alternative<Activate>(event.data)) {
                return send(Key::enter);
            } else if (std::holds_alternative<Cancel>(event.data)) {
                return send(Key::escape);
            }
        }
    }

private:
    gamepad::Navigator navigator;
    std::optional<WORD> previous;
    std::optional<DWORD> slot;
    Clock::time_point nextScan{};
};
}
