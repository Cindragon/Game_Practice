#ifndef PLATFORM_H
#define PLATFORM_H

// Stop the operating system's input method (e.g. Zhuyin) from taking game keys.
// Pass GetWindowHandle(). Does nothing outside Windows.
void DisableImeForWindow(void* windowHandle);

#endif // !PLATFORM_H
