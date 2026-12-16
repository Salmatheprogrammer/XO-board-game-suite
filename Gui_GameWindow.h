#pragma once
#include "Gui_Theme.h"      // windows.h
#include "Gui_Adapter.h"

// Registers the window class of the game windows (call once from WinMain).
void register_game_window_class(HINSTANCE hInst);

// Opens the window of one game. `create` makes a fresh game object (every new round gets a new one).
// The launcher is hidden while the game window is open and shown again when it closes.
void open_game_window(HINSTANCE hInst, HWND launcher, std::shared_ptr<GameAdapter> (*create)());
