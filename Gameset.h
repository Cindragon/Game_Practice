#ifndef GAMESET_H
#define GAMESET_H

#include "raylib.h"
#include <string>

// One screen of the program (a game). The menu shows again once `finished` is set.
class Scene {
public:
	virtual ~Scene() = default;
	virtual void Update(float dt) = 0;
	virtual void Draw() = 0;
	virtual int Width() const = 0;
	virtual int Height() const = 0;
	virtual const char* Title() const = 0;
	// JSON object describing the game's state. The web build publishes it as window.gameState
	// for the end-to-end tests (tests/e2e); nothing reads it on desktop.
	virtual std::string DebugState() const { return "{}"; }
	bool finished = false;
};

// ---- Settings (changed in the Option menu) ----
struct Settings {
	int musicVolume = 7;   // 0..10, 0 = off
	int soundVolume = 8;   // 0..10, 0 = off
};
extern Settings g_settings;

// Volume for a music stream whose own level is `base` (0..1), scaled by the setting.
float MusicVolume(float base);
// Play a sound effect at `base` (0..1), scaled by the setting.
void PlaySfx(Sound sound, float base = 1.0f);

// ---- Text ----
void LoadGameFont();
void UnloadGameFont();
Vector2 MeasureGameText(const std::string& text, float size);
void DrawGameText(const std::string& text, Vector2 pos, float size, Color fill,
	Color outline = BLANK, float outlineThickness = 0.0f);
// "Game Over!", score and high score centred in a width x height area.
void DrawGameOver(int width, int height, const std::string& scoreLine, const std::string& highScoreLine);
// Score text in the top-right corner and level text in the top-left corner.
void DrawHud(int width, const std::string& scoreLine, int level);
// "Paused!" in the middle of a width x height area.
void DrawPaused(int width, int height);

// ---- High scores ----
int LoadHighScore(const char* file);
void SaveHighScore(const char* file, int score);
void ResetHighScores();

// ---- Test support ----
// Quote and escape a string for JSON.
std::string JsonString(const std::string& text);

#endif // !GAMESET_H
