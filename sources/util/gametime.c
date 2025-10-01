#include "gametime.h"
#include <SDL3/SDL_timer.h>

void gametime_update(gametime_t* gametime) {
	gametime->last = gametime->now;
	gametime->now = SDL_GetTicksNS() / 1000000000.0;
	gametime->delta = gametime->now - gametime->last;
}
