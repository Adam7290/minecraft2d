#include "game.h"

int main(int argc, char* argv[]) {
	(void)argc; (void)argv;

	game_t game = { 0 };
	game_init(&game);
	game_create_layer(&game, LAYERID_WORLD);
	while (game.running == true) {
		game_update(&game);
		game_render(&game);
	}
	game_deinit(&game);

	return 0;
}
