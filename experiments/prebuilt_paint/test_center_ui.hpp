#pragma once
// SDL GUI for the development-only in-app Test Center.
// Compiled only when PAINT_ENABLE_TEST_CENTER=ON.
//
// The core (test_center.hpp) is SDL-free and runs on a worker thread; this UI
// only issues SDL render/event calls from the main thread, reads the shared
// result snapshot, and forwards button actions. No test here reads or writes
// artwork, autosave, favorites, or user files.
#include "hp7.hpp"

namespace paint {
namespace tc {

// Draws the full Test Center panel (called from App::render when menu==10).
void renderPanel(App& app);

// Handles a Test Center button action id (60..99). Only reached when menu==10.
void panelAction(App& app, int id);

// Cancels and joins any running test worker (called on app close).
void shutdown();

}  // namespace tc
}  // namespace paint
