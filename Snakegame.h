#ifndef SNAKEGAME_H
#define SNAKEGAME_H

#include "Gameset.h"

class SnakeGame : public Scene {
public:
	SnakeGame();
	~SnakeGame() override;
	void Update(float dt) override;
	void Draw() override;
	int Width() const override { return CELL * FIELD_W; }
	int Height() const override { return CELL * FIELD_H; }
	const char* Title() const override { return "Snake Game"; }
	std::string DebugState() const override;

private:
	static const int CELL = 16;
	static const int FIELD_W = 30;
	static const int FIELD_H = 20;
	static const int MAX_LENGTH = FIELD_W * FIELD_H + 1;   // whole field + 1 spare slot used by Move()
	static const int FOOD_COUNT = 3;

	struct Cell { int x, y; };
	Cell body[MAX_LENGTH] = {};
	Cell food[FOOD_COUNT] = {};
	int length = 4;
	int dir = 0;       // 0 down, 1 right, 2 up, 3 left
	int lastDir = 0;   // direction of the last step: stops reversing into yourself with two quick keys
	int foodEaten = 0, level = 1, score = 0, highScore = 0;
	float stepTime = 0.1f, timer = 0.0f;
	bool paused = false, dead = false;

	Texture2D blockTexture, bodyTexture, foodTexture;
	Sound eatSound, dieSound;

	void Move();
	void PlaceFood(int i);
	bool OnBody(int x, int y) const;
};

#endif // !SNAKEGAME_H
