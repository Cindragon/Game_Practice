#include "raylib.h"
#include "Gameset.h"
#include "Menu.h"
#include "Snakegame.h"
#include "Doodlejumpgame.h"
#include "Tetrisgame.h"
#include "Platform.h"
#include <memory>

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

static const int MENU_WIDTH = 600;
static const int MENU_HEIGHT = 600;
static const char* MENU_TITLE = "Gamemenu";

static Menu* g_menu = nullptr;
static std::unique_ptr<Scene> g_game;   // the running game, or null while the menu shows
static bool g_quit = false;

// Resize the window for the next screen and keep it centred on its monitor.
static void ResizeWindow(int width, int height) {
	SetWindowSize(width, height);
#if !defined(PLATFORM_WEB)
	int monitor = GetCurrentMonitor();
	SetWindowPosition((GetMonitorWidth(monitor) - width) / 2, (GetMonitorHeight(monitor) - height) / 2);
#endif
}

static void StartGame(std::unique_ptr<Scene> game) {
	g_menu->PauseMusic();
	ResizeWindow(game->Width(), game->Height());
	SetWindowTitle(game->Title());
	g_game = std::move(game);
}

static void BackToMenu() {
	g_game.reset();
	ResizeWindow(MENU_WIDTH, MENU_HEIGHT);
	SetWindowTitle(MENU_TITLE);
	g_menu->ResumeMusic();
}

#if defined(PLATFORM_WEB)
// Publish the current screen's state as window.gameState for the end-to-end tests.
EM_JS(void, PublishState, (const char* json), { window.gameState = JSON.parse(UTF8ToString(json)); });

static void ReportState() {
	std::string state = g_game
		? "{\"scene\":" + JsonString(g_game->Title()) + ",\"game\":" + g_game->DebugState() + "}"
		: "{\"scene\":\"menu\",\"menu\":" + g_menu->DebugState() + "}";
	static std::string last;
	if (state != last) {
		last = state;
		PublishState(state.c_str());
	}
}
#endif

static void Frame() {
	float dt = GetFrameTime();
	if (g_game) {
		g_game->Update(dt);
		if (g_game->finished) BackToMenu();
	}
	else {
		switch (g_menu->Update(dt)) {
		case MenuAction::PlaySnake:      StartGame(std::make_unique<SnakeGame>()); break;
		case MenuAction::PlayDoodleJump: StartGame(std::make_unique<DoodleJumpGame>()); break;
		case MenuAction::PlayTetris:     StartGame(std::make_unique<TetrisGame>()); break;
		case MenuAction::Quit:           g_quit = true; break;
		case MenuAction::None:           break;
		}
	}

	BeginDrawing();
	ClearBackground(BLACK);
	if (g_game) g_game->Draw();
	else g_menu->Draw();
	EndDrawing();
#if defined(PLATFORM_WEB)
	ReportState();
#endif
}

int main() {
#if defined(NDEBUG)
	SetTraceLogLevel(LOG_WARNING);   // only warnings and errors in release builds
#endif
	InitWindow(MENU_WIDTH, MENU_HEIGHT, MENU_TITLE);
	DisableImeForWindow(GetWindowHandle());
#if !defined(PLATFORM_WEB)
	ChangeDirectory(GetApplicationDirectory());   // assets are next to the exe
#endif
	SetExitKey(KEY_NULL);   // Esc is handled by the menu and the games
	InitAudioDevice();
	SetTargetFPS(60);
	LoadGameFont();
	g_menu = new Menu(MENU_WIDTH, MENU_HEIGHT);

#if defined(PLATFORM_WEB)
	emscripten_set_main_loop(Frame, 0, 1);
#else
	while (!WindowShouldClose() && !g_quit) {
		Frame();
	}
#endif

	g_game.reset();
	delete g_menu;
	UnloadGameFont();
	CloseAudioDevice();
	CloseWindow();
	return 0;
}
