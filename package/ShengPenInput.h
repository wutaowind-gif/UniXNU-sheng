#pragma once
#include "TouchPen.h"
#include "TouchPenStroke.h"
#include "FocusPenPressure.h"

// One serialized instance per connected pen. Times are monotonic nanoseconds.
// Caller owns HID dispatch, Bluetooth consent and the touch controller.
struct ShengPenInput {
    penStroke::StrokeState state{};
    uint64_t pressureTime = 0;
    uint32_t pressure = 0;
    bool connected = false;
    bool report(uint64_t ns, uint32_t id, const uint8_t *packet, size_t length) {
        uint32_t force = 0;
        if (!connected || !ns || ns < pressureTime ||
            !focus_pen_pressure(id, packet, length, &force)) return false;
        pressure = force;
        pressureTime = ns;
        return true;
    }
    penStroke::Output disconnect() {
        penStroke::Output out{};
        if (state.inRange) {
            out.action = penStroke::Action::ReleaseRange;
            out.lifting = state.tipDown;
            out.x = state.lastX;
            out.y = state.lastY;
        }
        *this = ShengPenInput{};
        return out;
    }
    penStroke::Output tick(uint64_t ns) {
        return state.onTimeoutTick(ns,pressure,pressureTime,connected);
    }
    // Return false to leave finger, lid and non-pen events to the existing driver.
    bool frame(uint64_t ns, const uint8_t *p, size_t n, penStroke::Output& out) {
        out = {};
        if (!p || n <= shengPen::kindOffset || p[shengPen::kindOffset] != shengPen::kind) return false;
        shengPen::Point xy{};
        if (shengPen::decode(p,n,state.inRange,xy)) {
            out=state.onFrame(ns,xy.x,xy.y,xy.tiltX,xy.tiltY,pressure,pressureTime,connected);
        } else {
            out=state.onMissedFrame(ns,pressure,pressureTime,connected);
        }
        return true;
    }
};
