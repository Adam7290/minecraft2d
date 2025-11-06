#pragma once
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_assert.h>

enum keystate_t {
	KEYSTATE_RELEASED,
	KEYSTATE_JUST_PRESSED,
	KEYSTATE_PRESSED,
	KEYSTATE_JUST_RELEASED,
	KEYSTATE_COUNT,
};
typedef Uint8 keystate_t; 

typedef struct inputmgr_t {
	keystate_t keys[SDL_SCANCODE_COUNT];
} inputmgr_t;

void inputmgr_update(inputmgr_t* inputmgr);
// Returns true if the key is currently being pressed
bool inputmgr_key_down(const inputmgr_t* inputmgr, SDL_Scancode key);
// Returns true if the key is currently not being pressed
bool inputmgr_key_up(const inputmgr_t* inputmgr, SDL_Scancode key);
// Returns true if the key was pressed THIS frame
bool inputmgr_key_pressed(const inputmgr_t* inputmgr, SDL_Scancode key);
// Returns true if the key was released THIS frame
bool inputmgr_key_released(const inputmgr_t* inputmgr, SDL_Scancode key);
