#ifndef DOODLEJUMPGAME_H
#define DOODLEJUMPGAME_H

#include "Gameset.h"

class DoodleJumpGame : public Scene {
public:
	DoodleJumpGame();
	~DoodleJumpGame() override;
	void Update(float dt) override;
	void Draw() override;
	int Width() const override { return 400; }
	int Height() const override { return 533; }
	const char* Title() const override { return "Sky Hopper"; }
	std::string DebugState() const override;

private:
	static const int PLATFORM_COUNT = 10;
	struct Point { int x, y; };
	Point plat[PLATFORM_COUNT] = {};
	int playerX = 100, playerY = 100, h = 200, level = 1, speed = 3;
	int score = 0, highScore = 0, savedHighScore = 0;
	float dy = 0.0f;
	float accumulator = 0.0f;   // the physics is tuned per 1/60 s step
	bool dead = false;

	Texture2D doodleTexture, platformTexture, backgroundTexture;
	Sound jumpSound, fallSound;

	void Step();
	void SaveRecord();
};

#endif // !DOODLEJUMPGAME_H
