#ifndef TETRISGAME_H
#define TETRISGAME_H

#include "Gameset.h"
#include <vector>

class TetrisGame : public Scene {
public:
	TetrisGame();
	~TetrisGame() override;
	void Update(float dt) override;
	void Draw() override;
	int Width() const override { return FIELD_W * BLOCK; }
	int Height() const override { return FIELD_H * BLOCK; }
	const char* Title() const override { return "Block Drop"; }
	std::string DebugState() const override;

private:
	static const int BLOCK = 40;        // block texture size in pixels
	static const int FIELD_W = 15;      // window width in blocks (playfield + "NEXT" panel)
	static const int FIELD_H = 20;
	static const int GROUND_W = 10;     // playfield width in blocks

	enum Type { None, O, I, L, J, T, Z, S, TYPE_COUNT };
	struct Cell { int x, y; };
	using Shape = std::vector<Cell>;

	Type field[GROUND_W][FIELD_H] = {};
	std::vector<Shape> shapes[TYPE_COUNT];
	Type currentType = None, nextType = None;
	int currentIndex = 0;
	Cell pos = { GROUND_W / 2, 0 };

	float delay = 0.3f, timer = 0.0f;
	int level = 1, line = 0, score = 0, highScore = 0;
	bool paused = false, dead = false;

	Texture2D blockTextures[TYPE_COUNT] = {};
	Texture2D backgroundTexture, backgroundZoneTexture;
	Sound lineSound;
	Music music;

	static Type RandomType();
	const Shape& CurrentShape() const { return shapes[currentType][currentIndex]; }
	void DrawShape(const Shape& shape, Cell at, Type type) const;
};

#endif // !TETRISGAME_H
