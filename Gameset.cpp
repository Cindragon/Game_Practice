#include "Gameset.h"
#include <cstdio>
#include <fstream>

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
// The browser version keeps high scores in localStorage (files would vanish on reload).
EM_JS(int, WebLoadInt, (const char* key), {
	try { var v = localStorage.getItem("gameset:" + UTF8ToString(key)); return v ? (parseInt(v, 10) | 0) : 0; }
	catch (e) { return 0; }
});
EM_JS(void, WebSaveInt, (const char* key, int value), {
	try { localStorage.setItem("gameset:" + UTF8ToString(key), String(value)); } catch (e) { console.warn("Could not save the high score: " + e); }
});
EM_JS(void, WebRemove, (const char* key), {
	try { localStorage.removeItem("gameset:" + UTF8ToString(key)); } catch (e) {}
});
#endif

Settings g_settings;

static Font g_font;
static const float FONT_SPACING = 1.0f;
static const char* const HIGH_SCORE_FILES[] = { "Snakehscore.txt", "Doodlejumphscore.txt", "Tetrishscore.txt" };

float MusicVolume(float base) {
	return base * (float)g_settings.musicVolume / 10.0f;
}

void PlaySfx(Sound sound, float base) {
	if (g_settings.soundVolume == 0) return;
	SetSoundVolume(sound, base * (float)g_settings.soundVolume / 10.0f);
	PlaySound(sound);
}

void LoadGameFont() {
	g_font = LoadFontEx("fonts/OpenSans-Bold.ttf", 64, nullptr, 0);
	SetTextureFilter(g_font.texture, TEXTURE_FILTER_BILINEAR);
}

void UnloadGameFont() {
	UnloadFont(g_font);
}

Vector2 MeasureGameText(const std::string& text, float size) {
	return MeasureTextEx(g_font, text.c_str(), size, FONT_SPACING);
}

void DrawGameText(const std::string& text, Vector2 pos, float size, Color fill, Color outline, float outlineThickness) {
	if (outlineThickness > 0.0f) {
		for (int dx = -1; dx <= 1; dx++) {
			for (int dy = -1; dy <= 1; dy++) {
				if (dx == 0 && dy == 0) continue;
				Vector2 p = { pos.x + dx * outlineThickness, pos.y + dy * outlineThickness };
				DrawTextEx(g_font, text.c_str(), p, size, FONT_SPACING, outline);
			}
		}
	}
	DrawTextEx(g_font, text.c_str(), pos, size, FONT_SPACING, fill);
}

void DrawGameOver(int width, int height, const std::string& scoreLine, const std::string& highScoreLine) {
	const int MAX_Text_Index = 3;
	const float size = 30.0f;
	Vector2 dead = MeasureGameText("Game Over!", size);
	Vector2 score = MeasureGameText(scoreLine, size);
	Vector2 high = MeasureGameText(highScoreLine, size);
	float step = (height - dead.y) / (MAX_Text_Index + 1);
	DrawGameText("Game Over!", { (width - dead.x) / 2.0f, step * 1 }, size, RED, WHITE, 1.5f);
	DrawGameText(scoreLine, { (width - score.x) / 2.0f, step * 2 }, size, BLUE, WHITE, 1.5f);
	DrawGameText(highScoreLine, { (width - high.x) / 2.0f, step * 3 }, size, BLUE, WHITE, 1.5f);
}

void DrawHud(int width, const std::string& scoreLine, int level) {
	const float size = 25.0f;
	Vector2 score = MeasureGameText(scoreLine, size);
	DrawGameText(scoreLine, { width - score.x - 5.0f, 0.0f }, size, BLUE, WHITE, 1.5f);
	DrawGameText("Level: " + std::to_string(level), { 2.0f, 0.0f }, size, BLUE, WHITE, 1.5f);
}

void DrawPaused(int width, int height) {
	const float size = 40.0f;
	Vector2 p = MeasureGameText("Paused!", size);
	DrawGameText("Paused!", { (width - p.x) / 2.0f, (height - p.y) / 2.0f }, size, BLUE, WHITE, 1.5f);
}

int LoadHighScore(const char* file) {
#if defined(PLATFORM_WEB)
	return WebLoadInt(file);
#else
	std::ifstream in(file);
	int value = 0;
	if (in >> value) return value;
	return 0;
#endif
}

void SaveHighScore(const char* file, int score) {
#if defined(PLATFORM_WEB)
	WebSaveInt(file, score);
#else
	std::ofstream out(file);
	out << score;
	out.flush();
	if (!out) TraceLog(LOG_WARNING, "Could not save the high score to %s", file);
#endif
}

void ResetHighScores() {
	for (const char* file : HIGH_SCORE_FILES) {
#if defined(PLATFORM_WEB)
		WebRemove(file);
#else
		std::remove(file);
#endif
	}
}

std::string JsonString(const std::string& text) {
	std::string out = "\"";
	for (char c : text) {
		if (c == '"' || c == '\\') out += '\\';
		out += c;
	}
	return out + "\"";
}
