#include "Doodlejumpgame.h"

static const char* HIGH_SCORE_FILE = "Doodlejumphscore.txt";
static const float STEP = 1.0f / 60.0f;
static const int MAX_SPEED = 9;   // sideways pixels per step; without a cap level 10 jumps half the screen per step

DoodleJumpGame::DoodleJumpGame() {
	doodleTexture = LoadTexture("Doodlejumpgame/doodle.png");
	backgroundTexture = LoadTexture("Doodlejumpgame/background.png");
	platformTexture = LoadTexture("Doodlejumpgame/platform.png");
	jumpSound = LoadSound("Doodlejumpgame/jump.wav");
	fallSound = LoadSound("Doodlejumpgame/fall.wav");
	highScore = savedHighScore = LoadHighScore(HIGH_SCORE_FILE);

	for (int i = 0; i < PLATFORM_COUNT; i++) {
		plat[i].x = GetRandomValue(0, Width() - platformTexture.width);
		plat[i].y = GetRandomValue(90, 530);
		for (int j = 0; j < i; j++) {
			if (plat[i].y == plat[j].y) {
				plat[i].y = GetRandomValue(90, 530);
			}
		}
	}
	// Always start with a platform under the doodle; with only random ones it could fall straight to "Game Over".
	plat[0] = { playerX + 10, 450 };
}

DoodleJumpGame::~DoodleJumpGame() {
	SaveRecord();   // left with Esc in the middle of a round
	UnloadTexture(doodleTexture);
	UnloadTexture(backgroundTexture);
	UnloadTexture(platformTexture);
	UnloadSound(jumpSound);
	UnloadSound(fallSound);
}

void DoodleJumpGame::SaveRecord() {
	if (highScore <= savedHighScore) return;
	SaveHighScore(HIGH_SCORE_FILE, highScore);
	savedHighScore = highScore;
}

// One 1/60 s physics step (same numbers as the original per-frame update at 60 FPS).
void DoodleJumpGame::Step() {
	if (IsKeyDown(KEY_RIGHT)) playerX += speed;
	if (IsKeyDown(KEY_LEFT)) playerX -= speed;

	dy += 0.2f;
	playerY = (int)(playerY + dy);
	if (playerY < h) {
		for (int i = 0; i < PLATFORM_COUNT; i++) {
			playerY = h;
			plat[i].y = (int)(plat[i].y - dy);
			if (plat[i].y > 553) {
				plat[i].y = 0;
				plat[i].x = GetRandomValue(0, Width() - platformTexture.width - 1);
			}
		}
	}

	if (playerY == h && dy < -1.62f) {
		score++;
		if (score % 300 == 0) {
			level++;
			speed = (int)(speed * 1.5f);
			if (speed > MAX_SPEED) speed = MAX_SPEED;
		}
		if (score > highScore) {
			highScore = score;
			if (score % 10 == 0) SaveRecord();   // once per point shown, not on every step
		}
	}

	for (int i = 0; i < PLATFORM_COUNT; i++) {
		if ((playerX + 50 > plat[i].x) && (playerX + 20 < plat[i].x + 68)
			&& (playerY + 70 > plat[i].y) && (playerY + 70 < plat[i].y + 14)
			&& (dy > 0)) {
			dy = -10.0f;
			PlaySfx(jumpSound);
		}
	}

	if (playerX > Width()) playerX = 0;
	if (playerX < 0) playerX = Width() - doodleTexture.width;

	if (playerY > 500 && !dead) {
		dead = true;
		SaveRecord();
		PlaySfx(fallSound, 0.2f);
	}
}

void DoodleJumpGame::Update(float dt) {
	if (IsKeyPressed(KEY_ESCAPE)) {
		finished = true;
		return;
	}
	if (dead) return;   // the round is over; stop the physics
	accumulator += dt;
	if (accumulator > 0.25f) accumulator = 0.25f;   // don't fast-forward after a stall
	while (accumulator >= STEP && !dead) {
		Step();
		accumulator -= STEP;
	}
}

void DoodleJumpGame::Draw() {
	DrawTexture(backgroundTexture, 0, 0, WHITE);
	DrawTexture(doodleTexture, playerX, playerY, WHITE);
	for (int i = 0; i < PLATFORM_COUNT; i++) {
		DrawTexture(platformTexture, plat[i].x, plat[i].y, WHITE);
	}

	DrawHud(Width(), "Score: " + std::to_string(score / 10), level);
	if (dead) {
		DrawGameOver(Width(), Height(), "Score: " + std::to_string(score / 10),
			"Highest Score: " + std::to_string(highScore / 10));
	}
}

std::string DoodleJumpGame::DebugState() const {
	return "{\"dead\":" + std::string(dead ? "true" : "false") + ",\"score\":" + std::to_string(score)
		+ ",\"highScore\":" + std::to_string(highScore) + ",\"level\":" + std::to_string(level)
		+ ",\"x\":" + std::to_string(playerX) + ",\"y\":" + std::to_string(playerY) + "}";
}
