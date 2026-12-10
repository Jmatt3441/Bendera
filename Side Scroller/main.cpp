#include "Game.h"

int main()
{
	#ifdef __EMSCRIPTEN__
	static Game game;
#else
	Game game;
#endif

	game.run();

	return 0;
}