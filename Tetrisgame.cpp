#include "Tetrisgame.h"

static const char* HIGH_SCORE_FILE = "Tetrishscore.txt";

TetrisGame::TetrisGame() {
	// Each shape lists its rotations; (0, 0) is the piece's anchor cell.
	shapes[O] = {
		{ {0, 0}, {1, 0}, {0, -1}, {1, -1} },
	};
	shapes[I] = {
		{ {0, -1}, {0, 0}, {0, 1}, {0, 2} },
		{ {-2, 0}, {-1, 0}, {0, 0}, {1, 0} },
	};
	shapes[L] = {
		{ {0, -1}, {0, 0}, {0, 1}, {1, 1} },
		{ {-1, 0}, {0, 0}, {1, 0}, {-1, 1} },
		{ {-1, -1}, {0, -1}, {0, 0}, {0, 1} },
		{ {1, -1}, {-1, 0}, {0, 0}, {1, 0} },
	};
	shapes[J] = {
		{ {0, -1}, {0, 0}, {-1, 1}, {0, 1} },
		{ {-1, -1}, {-1, 0}, {0, 0}, {1, 0} },
		{ {0, -1}, {1, -1}, {0, 0}, {0, 1} },
		{ {-1, 0}, {0, 0}, {1, 0}, {1, 1} },
	};
	shapes[T] = {
		{ {-1, 0}, {0, 0}, {1, 0}, {0, 1} },
		{ {0, -1}, {-1, 0}, {0, 0}, {0, 1} },
		{ {0, -1}, {-1, 0}, {0, 0}, {1, 0} },
		{ {0, -1}, {0, 0}, {1, 0}, {0, 1} },
	};
	shapes[Z] = {
		{ {-1, 0}, {0, 0}, {0, 1}, {1, 1} },
		{ {0, -1}, {-1, 0}, {0, 0}, {-1, 1} },
	};
	shapes[S] = {
		{ {0, 0}, {1, 0}, {-1, 1}, {0, 1} },
		{ {0, -1}, {0, 0}, {1, 0}, {1, 1} },
	};

	blockTextures[O] = LoadTexture("Tetrisgame/yellow.png");
	blockTextures[I] = LoadTexture("Tetrisgame/light_blue.png");
	blockTextures[L] = LoadTexture("Tetrisgame/orange.png");
	blockTextures[J] = LoadTexture("Tetrisgame/blue.png");
	blockTextures[T] = LoadTexture("Tetrisgame/red.png");
	blockTextures[Z] = LoadTexture("Tetrisgame/green.png");
	blockTextures[S] = LoadTexture("Tetrisgame/purple.png");
	backgroundTexture = LoadTexture("Tetrisgame/backgroundblack.png");
	backgroundZoneTexture = LoadTexture("Tetrisgame/backgroundzone.png");
	lineSound = LoadSound("Tetrisgame/line.wav");
	music = LoadMusicStream("Tetrisgame/music.wav");
	music.looping = true;
	SetMusicVolume(music, MusicVolume(0.6f));
	PlayMusicStream(music);

	highScore = LoadHighScore(HIGH_SCORE_FILE);
	currentType = RandomType();
	nextType = RandomType();
}

TetrisGame::~TetrisGame() {
	for (int t = O; t < TYPE_COUNT; t++) {
		UnloadTexture(blockTextures[t]);
	}
	UnloadTexture(backgroundTexture);
	UnloadTexture(backgroundZoneTexture);
	UnloadSound(lineSound);
	StopMusicStream(music);
	UnloadMusicStream(music);
}

TetrisGame::Type TetrisGame::RandomType() {
	return (Type)GetRandomValue(O, S);
}

void TetrisGame::Update(float dt) {
	if (IsKeyPressed(KEY_ESCAPE)) {
		finished = true;
		return;
	}
	UpdateMusicStream(music);
	if (dead) return;

	enum class Action { Hold, MoveDown, MoveRight, MoveLeft, Rotate };
	Action action = Action::Hold;
	auto pressed = [](int key) { return IsKeyPressed(key) || IsKeyPressedRepeat(key); };
	if (pressed(KEY_LEFT)) action = Action::MoveLeft;
	if (pressed(KEY_RIGHT)) action = Action::MoveRight;
	if (pressed(KEY_DOWN)) action = Action::MoveDown;
	if (pressed(KEY_UP)) action = Action::Rotate;
	if (IsKeyPressed(KEY_SPACE)) paused = !paused;

	if (paused) {
		action = Action::Hold;   // no moving or rotating while paused
	}
	else {
		timer += dt;
		// Gravity waits a frame when a key was pressed this frame, so the key press is never lost.
		if (timer >= delay && action == Action::Hold) {
			action = Action::MoveDown;
			timer = 0.0f;
		}
	}

	Cell nextPos = pos;
	int nextIndex = currentIndex;
	if (action == Action::Rotate) {
		nextIndex = (nextIndex + 1) % (int)shapes[currentType].size();
	}
	if (action == Action::MoveDown) nextPos.y++;
	if (action == Action::MoveLeft) nextPos.x--;
	if (action == Action::MoveRight) nextPos.x++;

	const Shape& nextShape = shapes[currentType][nextIndex];
	int countEmpty = 0;
	for (const Cell& d : nextShape) {
		Cell np = { nextPos.x + d.x, nextPos.y + d.y };
		if (np.x >= 0 && np.x < GROUND_W && np.y >= 0 && np.y < FIELD_H && field[np.x][np.y] == None) {
			countEmpty++;
		}
	}

	if (countEmpty == 4) {
		pos = nextPos;
		currentIndex = nextIndex;
		return;
	}
	if (action != Action::MoveDown) return;

	// The piece cannot fall further: lock it into the field.
	for (const Cell& d : CurrentShape()) {
		Cell np = { pos.x + d.x, pos.y + d.y };
		if (np.y >= 0) {
			field[np.x][np.y] = currentType;
		}
		else {
			dead = true;
		}
	}

	for (int y = 0; y < FIELD_H; y++) {
		bool isFull = true;
		for (int x = 0; x < GROUND_W; x++) {
			if (field[x][y] == None) isFull = false;
		}
		if (!isFull) continue;

		line++;
		if (line % 3 == 0) {
			level++;
			delay *= 0.9f;
		}
		score = line * 100;
		if (score > highScore) {
			highScore = score;
			SaveHighScore(HIGH_SCORE_FILE, highScore);
		}
		PlaySfx(lineSound);
		for (int ty = y; ty > 0; ty--) {
			for (int x = 0; x < GROUND_W; x++) {
				field[x][ty] = field[x][ty - 1];
			}
		}
		for (int x = 0; x < GROUND_W; x++) {
			field[x][0] = None;
		}
	}

	pos = { GROUND_W / 2, 0 };
	currentType = nextType;
	nextType = RandomType();
	currentIndex = 0;

	// No room for the new piece: game over. (Cells above the top edge do not count.)
	for (const Cell& d : CurrentShape()) {
		Cell np = { pos.x + d.x, pos.y + d.y };
		if (np.y >= 0 && field[np.x][np.y] != None) dead = true;
	}

	if (dead) StopMusicStream(music);
}

void TetrisGame::DrawShape(const Shape& shape, Cell at, Type type) const {
	for (const Cell& d : shape) {
		DrawTexture(blockTextures[type], (at.x + d.x) * BLOCK, (at.y + d.y) * BLOCK, WHITE);
	}
}

void TetrisGame::Draw() {
	Rectangle src = { 0, 0, (float)backgroundZoneTexture.width, (float)backgroundZoneTexture.height };
	Rectangle dst = { 0, 0, (float)Width(), (float)Height() };
	DrawTexturePro(backgroundZoneTexture, src, dst, { 0, 0 }, 0.0f, WHITE);

	// Tile the dark playfield background (drawn by hand: repeat-wrap needs power-of-two textures on the web).
	const int groundPixels = GROUND_W * BLOCK;
	const bool hasBackground = backgroundTexture.width > 0 && backgroundTexture.height > 0;   // size 0 (file missing) would loop forever
	for (int x = 0; hasBackground && x < groundPixels; x += backgroundTexture.width) {
		for (int y = 0; y < Height(); y += backgroundTexture.height) {
			int w = backgroundTexture.width < groundPixels - x ? backgroundTexture.width : groundPixels - x;
			DrawTextureRec(backgroundTexture, { 0, 0, (float)w, (float)backgroundTexture.height }, { (float)x, (float)y }, WHITE);
		}
	}

	for (int x = 0; x < GROUND_W; x++) {
		for (int y = 0; y < FIELD_H; y++) {
			if (field[x][y] != None) {
				DrawTexture(blockTextures[field[x][y]], x * BLOCK, y * BLOCK, WHITE);
			}
		}
	}
	if (!dead) {
		DrawShape(CurrentShape(), pos, currentType);
	}
	DrawShape(shapes[nextType][0], { 12, 5 }, nextType);

	DrawHud(Width(), "Score: " + std::to_string(score), level);
	DrawGameText("NEXT", { groundPixels + BLOCK * 1.5f, BLOCK * 2.0f }, 32.0f, BLUE, WHITE, 1.5f);

	if (paused) {
		DrawPaused(groundPixels, Height());
	}
	if (dead) {
		DrawGameOver(groundPixels, Height(), "Score: " + std::to_string(score),
			"Highest Score: " + std::to_string(highScore));
	}
}

std::string TetrisGame::DebugState() const {
	int filled = 0;
	for (int x = 0; x < GROUND_W; x++)
		for (int y = 0; y < FIELD_H; y++)
			if (field[x][y] != None) filled++;
	return "{\"paused\":" + std::string(paused ? "true" : "false") + ",\"dead\":" + (dead ? "true" : "false")
		+ ",\"score\":" + std::to_string(score) + ",\"highScore\":" + std::to_string(highScore)
		+ ",\"level\":" + std::to_string(level) + ",\"lines\":" + std::to_string(line)
		+ ",\"piece\":" + std::to_string((int)currentType) + ",\"rotation\":" + std::to_string(currentIndex)
		+ ",\"x\":" + std::to_string(pos.x) + ",\"y\":" + std::to_string(pos.y)
		+ ",\"filledCells\":" + std::to_string(filled) + "}";
}
