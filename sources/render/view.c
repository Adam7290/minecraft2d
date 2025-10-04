#include "view.h"
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_assert.h>

SDL_FPoint view_transform(SDL_Renderer* renderer, const view_t* view, tileposf_t tileposf) {
	tilepos_t logical_presentation; SDL_RendererLogicalPresentation _unused0;
	SDL_assert(SDL_GetRenderLogicalPresentation(renderer, &logical_presentation.x, &logical_presentation.y, &_unused0) == true);

	tileposf_t result = tileposf;
	result = tileposf_sub(result, view->pos);
	result = tileposf_add(result, (tileposf_t){ view->origin.x * logical_presentation.x, view->origin.y * logical_presentation.y });
	return (SDL_FPoint){ result.x, result.y }; 
}
