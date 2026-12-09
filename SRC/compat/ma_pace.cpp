/* Pace Inst3d::moveloop to the 20 ms sim step.
   libwinpthread clock_nanosleep(CLOCK_MONOTONIC) returns EINVAL, so the
   old wait did not wait and the flight ran at tens of times real time.
   The step length is unchanged. MA_SIM_TICK_MS overrides it. MA_NO_SIM_PACE
   turns the wait off. MA_TRACE_PACE=1 prints the measured period. */
#pragma pack(push, 8)
#include <SDL2/SDL.h>
#pragma pack(pop)
#if defined(_WIN32)
/* Declared here so the game's windows.h stub is not pulled in. */
extern "C" __declspec(dllimport) unsigned int __stdcall timeBeginPeriod(unsigned int);
#endif
#include <stdio.h>
#include <stdlib.h>

static unsigned g_ma_sim_ms = 0;
extern "C" unsigned ma_sim_ms(void) { return g_ma_sim_ms; }

extern "C" void ma_sim_pace(void)
{
	static long tick_ns = -1;
	static int armed = 0;
	if (!armed) {
		const char* e = getenv("MA_SIM_TICK_MS");
		long ms = (e && e[0]) ? atol(e) : 20;
		if (ms < 1) ms = 1;
		tick_ns = ms * 1000000L;
		armed = 1;
		if (!getenv("MA_NO_SIM_PACE")) {
			if (SDL_WasInit(SDL_INIT_TIMER) == 0) {
				if (SDL_InitSubSystem(SDL_INIT_TIMER) != 0)
					fprintf(stderr, "[pace] SDL_InitSubSystem(TIMER) failed: %s\n", SDL_GetError());
			}
#if defined(_WIN32)
			unsigned int mr = timeBeginPeriod(1);
			if (mr != 0)
				fprintf(stderr, "[pace] timeBeginPeriod(1) failed (%u); the tick may run fast\n", (unsigned)mr);
#endif
			fprintf(stderr, "[pace] %ld ms absolute deadline\n", tick_ns / 1000000L);
			fflush(stderr);
		}
	}
	g_ma_sim_ms += (unsigned)(tick_ns / 1000000L);
	if (getenv("MA_NO_SIM_PACE")) return;
	static Uint64 next = 0;
	static int inited = 0;
	static int trace = -1;
	static int ticks = 0;
	static Uint64 t0 = 0;
	if (trace < 0) trace = getenv("MA_TRACE_PACE") ? 1 : 0;
	Uint64 freq = SDL_GetPerformanceFrequency();
	if (freq == 0) {
		static int n = 0;
		if (n++ < 3) fprintf(stderr, "[pace] SDL_GetPerformanceFrequency returned 0\n");
		return;
	}
	Uint64 now = SDL_GetPerformanceCounter();
	if (trace && ticks == 0) t0 = now;
	ticks++;
	Uint64 step = (Uint64)tick_ns * freq / 1000000000ull;
	if (step < 1) step = 1;
	if (!inited) { next = now; inited = 1; }
	next += step;
	if (now > next && (now - next) > freq / 10) {
		next = now;   /* more than 100 ms behind: resync, do not burst */
		return;
	}
	while (SDL_GetPerformanceCounter() < next) {
		now = SDL_GetPerformanceCounter();
		if (now >= next) break;
		Uint64 left = next - now;
		unsigned left_ms = (unsigned)(left * 1000ull / freq);
		if (left_ms >= 2) {
			Uint64 a = SDL_GetPerformanceCounter();
			SDL_Delay(left_ms - 1);
			Uint64 b = SDL_GetPerformanceCounter();
			double got = (double)(b - a) * 1000.0 / (double)freq;
			if (got + 0.5 < (double)(left_ms - 1) * 0.5) {
				static int n = 0;
				if (n++ < 4)
					fprintf(stderr, "[pace] sleep returned early: asked %u ms, waited %.2f ms\n",
					        left_ms - 1, got);
			}
		}
	}
	if (trace && ticks % 50 == 0) {
		double ms = (double)(SDL_GetPerformanceCounter() - t0) * 1000.0 / (double)freq;
		fprintf(stderr, "[pace] %d ticks in %.1f ms (%.2f ms/tick)\n", ticks, ms, ms / ticks);
	}
}
