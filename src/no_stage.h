/* The PS1 has neither the memory nor the time for the 3D stages of the arcade: they are not loaded, animated or drawn.
 * A tiled floor (src/port/flat_floor.c) and a printed scenery (src/port/decor.c) replace them; stage_id keeps its value
 * for the lighting, the colours, the shadows, the collisions and the music. */
#ifndef NO_STAGE_H
#define NO_STAGE_H

#ifdef PORT_PS1
#define STAGE_DECOR_ACTIVE() 0
#define STAGE_SELECTOR()     (-1)
void flat_floor_draw(void);
void floor_tiles_draw(int *pos);
#else
#define STAGE_DECOR_ACTIVE() (stage_id != 0xE)
#define STAGE_SELECTOR()     stage_id
#endif

#endif
