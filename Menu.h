#ifndef MENU_H
#define MENU_H

#include "Gameset.h"
#include <string>
#include <vector>

enum class MenuAction { None, PlaySnake, PlayDoodleJump, PlayTetris, Quit };

class Menu {
public:
	Menu(int width, int height);
	~Menu();
	MenuAction Update(float dt);
	void Draw();
	// Background music: paused while a game is running.
	void PauseMusic();
	void ResumeMusic();
	// JSON for the end-to-end tests (see Scene::DebugState).
	std::string DebugState() const;

private:
	enum class Page { Main, Games, Options, ConfirmReset };
	enum OptionItem { OptMusic, OptSound, OptReset, OptBack, OPTION_COUNT };

	int width, height;
	Page page = Page::Main;
	int mainIndex = 0, gamesIndex = 0, optionIndex = 0;
	bool confirmYes = false;                           // selected answer on the reset confirmation
	int savedMusicVolume = 7, savedSoundVolume = 8;   // restored when a muted setting is switched back on
	std::string message;                               // short notice under the Option items
	float messageTimer = 0.0f;

	Texture2D background;
	Sound selectSound;
	Music bgm;

	std::vector<std::string> Items() const;
	int& SelectedIndex();
	void ApplyMusicVolume();
	MenuAction Select();
	void ChangeVolume(int delta);
	void DrawItems(const std::vector<std::string>& items, int selected) const;
	void DrawCentered(const std::string& text, float y, float size, Color fill) const;
};

#endif // !MENU_H
