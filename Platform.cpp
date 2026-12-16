// Windows-only helpers. Kept in their own file because <windows.h> clashes with raylib names
// (CloseWindow, DrawText, Rectangle, PlaySound, ...).
#include "Platform.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <imm.h>

void DisableImeForWindow(void* windowHandle) {
	// With a Chinese/Japanese input method on, Space and letter keys go to the IME
	// instead of the game (pause and Y/N did nothing). Detach the IME from our window.
	ImmAssociateContextEx((HWND)windowHandle, nullptr, 0);
}
#else
void DisableImeForWindow(void*) {}
#endif
