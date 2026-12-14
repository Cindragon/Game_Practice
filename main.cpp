#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <cstring>
#include "Gameset.h"
#include "Snakegame.h"
#include "Doodlejumpgame.h"
#include "Tetrisgame3.h"
#include "Menu.h"

using namespace std;

int main() {
	const int windowWidth = 600;
	const int windowHeight = 600;
	sf::Vector2i WindowSize(windowWidth, windowHeight);
	sf::RenderWindow window(sf::VideoMode(WindowSize.x, WindowSize.y), "Gamemenu");
	Menu menu((float)window.getSize().x, (float)window.getSize().y);
	menu.setbackground((float)WindowSize.x, (float)WindowSize.y);
	window.setFramerateLimit(60);
	bool selected = false;
	while (window.isOpen()) {
		sf::Event evt;
		while (window.pollEvent(evt)) {
			switch (evt.type) {
			// Esc on key *press*: the release of the Esc that quit a game
			// arrives here after the game window closes and must not exit too.
			case sf::Event::KeyPressed:
				if (evt.key.code == sf::Keyboard::Escape) {
					if (menu.menunumbers == 1) {
						menu.menunumbers = 0;   // back to the main menu
					}
					else {
						window.close();
						return EXIT_SUCCESS;
					}
				}
				break;
			case sf::Event::KeyReleased:
				switch (evt.key.code) {
				case sf::Keyboard::Up:
					menu.MoveUp();
					break;
				case sf::Keyboard::Down:
					menu.MoveDown();
					break;

				case sf::Keyboard::Return:
					if (menu.menunumbers == 0) {
						switch (menu.GetPressedItem())
						{
						case 0:
							cout << "Play Button has been Pressed" << endl;
							selected = true;
							menu.menunumbers = 1;
							break;
						case 1:
							selected = true;
							cout << "Option Button has been Pressed" << endl;
							break;
						case 2:
							selected = true;
							window.close();
							break;
						}
					}
					else if (menu.menunumbers == 1) {
						switch (menu.GetPressedItem2()) {
						case 0:
							selected = true;
							cout << "Snake Game has Started" << endl;
							Snake();
							break;
						case 1:
							selected = true;
							cout << "Doodle Jump Game has Started" << endl;
							DoodleJump();
							break;
						case 2:
							selected = true;
							cout << "Tetris Game has Started" << endl;
							Tetris3();
							break;
						case 3:
							selected = true;
							cout << "Return Button has been Pressed" << endl;
							menu.menunumbers = 0;
						}
					}
				}
				break;
			case sf::Event::Closed:
				window.close();
				return EXIT_SUCCESS;
				break;
			}
		}
		if (selected) {
			menu.selected.play();
			selected = false;
		}
		window.clear();
		window.draw(menu.background);
		menu.draw(window);
		window.display();
	}
}