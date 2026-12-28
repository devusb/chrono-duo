/* movie_stub.c: no-op movie stubs for Chrono Duo v1.1.0 (PS1 FMV cutscenes deferred). */
#include "movie/movie.h"

Flow MoviePlay(Movie movie)
{
    (void)movie;
    return FLOW_DONE;
}

void movie_off(void) {}
bool movie_shows(void) { return false; }
TouchGame MovieTouchGame(void) { return (TouchGame){ 0 }; }
void movie_follow(void) {}
void movie_draw(void) {}
void movie_mix(float *lr, u32 frames) { (void)lr; (void)frames; }
void movie_quality_start(void) {}
int movie_quality(void) { return MOVIE_CPU; }
void movie_quality_cycle(void) {}
