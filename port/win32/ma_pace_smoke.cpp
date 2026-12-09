/* Headless: ma_sim_pace must actually wait about 20 ms per tick.
   The broken clock_nanosleep path finished 20 ticks in a few milliseconds. */
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <stdio.h>

extern "C" void ma_sim_pace(void);

int main(void)
{
	SDL_SetMainReady();
	const int n = 20;
	Uint64 f = SDL_GetPerformanceFrequency();
	Uint64 a = SDL_GetPerformanceCounter();
	for (int i = 0; i < n; i++) ma_sim_pace();
	double ms = (double)(SDL_GetPerformanceCounter() - a) * 1000.0 / (double)f;
	double per = ms / n;
	fprintf(stderr, "[pace-smoke] %d ticks in %.1f ms (%.2f ms/tick)\n", n, ms, per);
	/* 20 absolute 20 ms deadlines. Wine's timer is coarse, so the floor is
	   well under 20 ms/tick and still far above the old free-run (~0.5 ms). */
	if (per < 12.0 || per > 60.0) {
		fprintf(stderr, "[pace-smoke] FAIL expected about 20 ms/tick\n");
		return 1;
	}
	fprintf(stderr, "[pace-smoke] ok\n");
	return 0;
}
