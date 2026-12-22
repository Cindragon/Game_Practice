#include "Snakegame.h"

static const char* HIGH_SCORE_FILE = "Snakehscore.txt";

SnakeGame::SnakeGame() {
	blockTexture = LoadTexture("Snakegame/white.png");
	bodyTexture = LoadTexture("Snakegame/red.png");
	foodTexture = LoadTexture("Snakegame/green.png");
	eatSound = LoadSound("Snakegame/eat.wav");
	dieSound = LoadSound("Snakegame/die.wav");
	highScore = LoadHighScore(HIGH_SCORE_FILE);

	for (int i = 0; i < length; i++) {
		body[i] = { 2, 5 - i };
	}
	for (Cell& f : food) f = { -1, -1 };   // not placed yet
	for (int i = 0; i < FOOD_COUNT; i++) {
		PlaceFood(i);
	}
}

SnakeGame::~SnakeGame() {
	UnloadTexture(blockTexture);
	UnloadTexture(bodyTexture);
	UnloadTexture(foodTexture);
	UnloadSound(eatSound);
	UnloadSound(dieSound);
}

bool SnakeGame::OnBody(int x, int y) const {
	for (int j = 0; j < length; j++) {
		if (body[j].x == x && body[j].y == y) return true;
	}
	return false;
}

void SnakeGame::PlaceFood(int i) {
	// Pick among the free cells: not on the snake and not on another food.
	food[i] = { -1, -1 };   // stays off the field when no cell is free
	Cell freeCells[FIELD_W * FIELD_H];
	int count = 0;
	for (int x = 0; x < FIELD_W; x++) {
		for (int y = 0; y < FIELD_H; y++) {
			bool taken = OnBody(x, y);
			for (const Cell& f : food) {
				if (f.x == x && f.y == y) taken = true;
			}
			if (!taken) freeCells[count++] = { x, y };
		}
	}
	if (count > 0) food[i] = freeCells[GetRandomValue(0, count - 1)];
}

void SnakeGame::Move() {
	for (int i = length; i > 0; i--) {
		body[i] = body[i - 1];
	}

	lastDir = dir;
	if (dir == 0) body[0].y += 1;
	if (dir == 1) body[0].x += 1;
	if (dir == 2) body[0].y -= 1;
	if (dir == 3) body[0].x -= 1;

	for (int i = 0; i < FOOD_COUNT; i++) {
		if (body[0].x == food[i].x && body[0].y == food[i].y) {
			PlaySfx(eatSound, 0.2f);
			if (length < MAX_LENGTH - 1) length++;
			foodEaten++;
			if (foodEaten % 5 == 0) {
				level++;
				stepTime *= 0.8f;
			}
			score = foodEaten * 10;
			if (score > highScore) {
				highScore = score;
				SaveHighScore(HIGH_SCORE_FILE, highScore);
			}
			PlaceFood(i);
		}
	}

	bool hitWall = body[0].x >= FIELD_W || body[0].x < 0 || body[0].y >= FIELD_H || body[0].y < 0;
	bool hitSelf = false;
	for (int i = 1; i < length; i++) {
		if (body[0].x == body[i].x && body[0].y == body[i].y) {
			hitSelf = true;
			break;
		}
	}
	if (hitWall || hitSelf) {
		dead = true;
		PlaySfx(dieSound, 0.3f);
	}
}

void SnakeGame::Update(float dt) {
	if (IsKeyPressed(KEY_ESCAPE)) {
		finished = true;
		return;
	}
	if (IsKeyPressed(KEY_DOWN) && lastDir != 2) dir = 0;
	if (IsKeyPressed(KEY_RIGHT) && lastDir != 3) dir = 1;
	if (IsKeyPressed(KEY_UP) && lastDir != 0) dir = 2;
	if (IsKeyPressed(KEY_LEFT) && lastDir != 1) dir = 3;
	if (IsKeyPressed(KEY_SPACE) && !dead) paused = !paused;

	if (!paused && !dead) {
		timer += dt;
		if (timer >= stepTime) {
			timer = 0.0f;
			Move();
		}
	}
}

void SnakeGame::Draw() {
	for (int i = 0; i < FIELD_W; i++) {
		for (int j = 0; j < FIELD_H; j++) {
			DrawTexture(blockTexture, i * CELL, j * CELL, WHITE);
		}
	}
	for (int i = 0; i < length; i++) {
		DrawTexture(bodyTexture, body[i].x * CELL, body[i].y * CELL, WHITE);
	}
	for (int i = 0; i < FOOD_COUNT; i++) {
		DrawTexture(foodTexture, food[i].x * CELL, food[i].y * CELL, WHITE);
	}

	DrawHud(Width(), "Score: " + std::to_string(score), level);
	if (paused) {
		DrawPaused(Width(), Height());
	}
	if (dead) {
		DrawGameOver(Width(), Height(), "Score: " + std::to_string(score),
			"Highest Score: " + std::to_string(highScore));
	}
}

std::string SnakeGame::DebugState() const {
	return "{\"paused\":" + std::string(paused ? "true" : "false") + ",\"dead\":" + (dead ? "true" : "false")
		+ ",\"score\":" + std::to_string(score) + ",\"highScore\":" + std::to_string(highScore)
		+ ",\"level\":" + std::to_string(level) + ",\"length\":" + std::to_string(length)
		+ ",\"dir\":" + std::to_string(dir) + ",\"head\":[" + std::to_string(body[0].x) + "," + std::to_string(body[0].y) + "]}";
}
