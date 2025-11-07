#include "inputmgr.h"
#include <SDL3/SDL_assert.h>
#include <SDL3/SDL_log.h>

void inputmgr_update(inputmgr_t* inputmgr) {
	SDL_assert_always(inputmgr != NULL);

	int keyslen = 0;
	const bool* keys = SDL_GetKeyboardState(&keyslen);
	SDL_assert_always(keyslen <= SDL_SCANCODE_COUNT);

	for (int i = 0; i < keyslen; i++) {
		keystate_t* keystate = &inputmgr->keys[i];
		bool down = keys[i];
		if (down == true) {
			if (*keystate == KEYSTATE_JUST_PRESSED) {
				*keystate = KEYSTATE_PRESSED;
			} else if (*keystate != KEYSTATE_PRESSED) {
				*keystate = KEYSTATE_JUST_PRESSED;
			}
		} else {
			if (*keystate == KEYSTATE_JUST_RELEASED) {
				*keystate = KEYSTATE_RELEASED;
			} else if (*keystate != KEYSTATE_RELEASED) {
				*keystate = KEYSTATE_JUST_RELEASED;
			}
		}
	}
}

bool inputmgr_key_down(const inputmgr_t* inputmgr, SDL_Scancode key) {
	SDL_assert(key < SDL_SCANCODE_COUNT);
	return inputmgr->keys[key] == KEYSTATE_PRESSED || inputmgr->keys[key] == KEYSTATE_JUST_PRESSED;
}

bool inputmgr_key_up(const inputmgr_t* inputmgr, SDL_Scancode key) {
	return !inputmgr_key_down(inputmgr, key);
}

bool inputmgr_key_pressed(const inputmgr_t* inputmgr, SDL_Scancode key) {
	SDL_assert(key < SDL_SCANCODE_COUNT);
	return inputmgr->keys[key] == KEYSTATE_JUST_PRESSED;
}

bool inputmgr_key_released(const inputmgr_t* inputmgr, SDL_Scancode key) {
	SDL_assert(key < SDL_SCANCODE_COUNT);
	return inputmgr->keys[key] == KEYSTATE_JUST_RELEASED;
}
