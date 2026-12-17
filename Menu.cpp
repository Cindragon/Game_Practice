#include "Menu.h"

static const float BGM_LEVEL = 0.6f;   // level of bgm.wav at 100 % music volume

static std::string VolumeText(int volume) {
	return volume == 0 ? std::string("Off") : std::to_string(volume * 10) + "%";
}

Menu::Menu(int width, int height) : width(width), height(height) {
	background = LoadTexture("background.png");
	SetTextureFilter(background, TEXTURE_FILTER_BILINEAR);
	selectSound = LoadSound("mainmenu/select.wav");
	bgm = LoadMusicStream("mainmenu/bgm.wav");
	bgm.looping = true;
	ApplyMusicVolume();
	PlayMusicStream(bgm);
}

Menu::~Menu() {
	UnloadTexture(background);
	UnloadSound(selectSound);
	StopMusicStream(bgm);
	UnloadMusicStream(bgm);
}

void Menu::PauseMusic() { PauseMusicStream(bgm); }
void Menu::ResumeMusic() { ResumeMusicStream(bgm); }

void Menu::ApplyMusicVolume() {
	SetMusicVolume(bgm, MusicVolume(BGM_LEVEL));
}

std::vector<std::string> Menu::Items() const {
	switch (page) {
	case Page::Main:
#if defined(PLATFORM_WEB)
		return { "Play", "Option" };   // a web page has nothing to exit to
#else
		return { "Play", "Option", "Exit" };
#endif
	case Page::Games:
		return { "Snake", "Sky Hopper", "Block Drop", "Return" };
	default:
		return { "Music: " + VolumeText(g_settings.musicVolume),
				 "Sound: " + VolumeText(g_settings.soundVolume),
				 "Reset High Scores",
				 "Return" };
	}
}

int& Menu::SelectedIndex() {
	if (page == Page::Main) return mainIndex;
	if (page == Page::Games) return gamesIndex;
	return optionIndex;
}

void Menu::ChangeVolume(int delta) {
	int& volume = optionIndex == OptMusic ? g_settings.musicVolume : g_settings.soundVolume;
	volume += delta;
	if (volume < 0) volume = 0;
	if (volume > 10) volume = 10;
	if (optionIndex == OptMusic) ApplyMusicVolume();
	else PlaySfx(selectSound);   // preview the new sound volume
}

MenuAction Menu::Select() {
	PlaySfx(selectSound);
	switch (page) {
	case Page::Main:
		if (mainIndex == 0) page = Page::Games;
		if (mainIndex == 1) page = Page::Options;
		if (mainIndex == 2) return MenuAction::Quit;
		break;
	case Page::Games:
		if (gamesIndex == 0) return MenuAction::PlaySnake;
		if (gamesIndex == 1) return MenuAction::PlayDoodleJump;
		if (gamesIndex == 2) return MenuAction::PlayTetris;
		page = Page::Main;
		break;
	case Page::Options:
		if (optionIndex == OptMusic) {   // Enter switches music off / back on
			if (g_settings.musicVolume > 0) { savedMusicVolume = g_settings.musicVolume; g_settings.musicVolume = 0; }
			else g_settings.musicVolume = savedMusicVolume > 0 ? savedMusicVolume : 7;
			ApplyMusicVolume();
		}
		if (optionIndex == OptSound) {   // Enter switches sound effects off / back on
			if (g_settings.soundVolume > 0) { savedSoundVolume = g_settings.soundVolume; g_settings.soundVolume = 0; }
			else { g_settings.soundVolume = savedSoundVolume > 0 ? savedSoundVolume : 8; PlaySfx(selectSound); }
		}
		if (optionIndex == OptReset) {
			confirmYes = false;   // "No" is the safe default
			page = Page::ConfirmReset;
		}
		if (optionIndex == OptBack) page = Page::Main;
		break;
	case Page::ConfirmReset:
		break;
	}
	return MenuAction::None;
}

MenuAction Menu::Update(float dt) {
	UpdateMusicStream(bgm);
	if (messageTimer > 0.0f) messageTimer -= dt;

	if (page == Page::ConfirmReset) {
		if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_RIGHT)) confirmYes = !confirmYes;
		bool enter = IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
		if (IsKeyPressed(KEY_Y) || (enter && confirmYes)) {
			PlaySfx(selectSound);
			ResetHighScores();
			message = "High scores reset";
			messageTimer = 2.0f;
			page = Page::Options;
		}
		else if (IsKeyPressed(KEY_N) || IsKeyPressed(KEY_ESCAPE) || enter) {
			PlaySfx(selectSound);
			page = Page::Options;
		}
		return MenuAction::None;
	}

	if (IsKeyPressed(KEY_ESCAPE)) {
#if !defined(PLATFORM_WEB)
		if (page == Page::Main) return MenuAction::Quit;
#endif
		page = Page::Main;
		return MenuAction::None;
	}

	int count = (int)Items().size();
	int& index = SelectedIndex();
	if (IsKeyPressed(KEY_UP)) index = (index + count - 1) % count;
	if (IsKeyPressed(KEY_DOWN)) index = (index + 1) % count;
	if (page == Page::Options && (optionIndex == OptMusic || optionIndex == OptSound)) {
		if (IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) ChangeVolume(-1);
		if (IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) ChangeVolume(+1);
	}
	if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
		return Select();
	}
	return MenuAction::None;
}

void Menu::DrawCentered(const std::string& text, float y, float size, Color fill) const {
	Vector2 m = MeasureGameText(text, size);
	DrawGameText(text, { (width - m.x) / 2.0f, y }, size, fill, BLUE, 1.0f);
}

void Menu::DrawItems(const std::vector<std::string>& items, int selected) const {
	int count = (int)items.size();
	for (int i = 0; i < count; i++) {
		float y = (float)height / (count + 1) * (i + 1);
		DrawCentered(items[i], y, 35.0f, i == selected ? RED : WHITE);
	}
}

void Menu::Draw() {
	Rectangle src = { 0, 0, (float)background.width, (float)background.height };
	Rectangle dst = { 0, 0, (float)width, (float)height };
	DrawTexturePro(background, src, dst, { 0, 0 }, 0.0f, WHITE);

	if (page == Page::ConfirmReset) {
		DrawCentered("Reset all high scores?", height / 3.0f, 35.0f, WHITE);
		const float size = 35.0f;
		Vector2 yes = MeasureGameText("Yes", size);
		DrawGameText("Yes", { width / 2.0f - 60.0f - yes.x / 2.0f, height / 2.0f }, size, confirmYes ? RED : WHITE, BLUE, 1.0f);
		Vector2 no = MeasureGameText("No", size);
		DrawGameText("No", { width / 2.0f + 60.0f - no.x / 2.0f, height / 2.0f }, size, confirmYes ? WHITE : RED, BLUE, 1.0f);
		DrawCentered("Left / Right: choose    Enter: confirm    Esc: cancel", height - 40.0f, 18.0f, WHITE);
		return;
	}

	DrawItems(Items(), SelectedIndex());
	if (page == Page::Options) {
		DrawCentered("Left / Right: volume    Enter: on / off    Esc: back", height - 40.0f, 18.0f, WHITE);
		if (messageTimer > 0.0f) {
			DrawCentered(message, height - 80.0f, 22.0f, YELLOW);
		}
	}
}

std::string Menu::DebugState() const {
	static const char* PAGE_NAMES[] = { "main", "games", "options", "confirmReset" };
	std::string items;
	for (const std::string& item : Items()) items += (items.empty() ? "" : ",") + JsonString(item);
	int selected = page == Page::Main ? mainIndex : page == Page::Games ? gamesIndex : optionIndex;
	return "{\"page\":\"" + std::string(PAGE_NAMES[(int)page]) + "\",\"selected\":" + std::to_string(selected)
		+ ",\"items\":[" + items + "],\"confirmYes\":" + (confirmYes ? "true" : "false")
		+ ",\"musicVolume\":" + std::to_string(g_settings.musicVolume)
		+ ",\"soundVolume\":" + std::to_string(g_settings.soundVolume)
		+ ",\"message\":" + JsonString(messageTimer > 0.0f ? message : "") + "}";
}
