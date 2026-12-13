#include <stdlib.h>
#include <time.h>
#ifdef WIN32
#include <windows.h>
#endif

#include "config.h"
#include "network.h"
#include "simulation.h"
#include "display.h"

void millisleep(int millis)
{
   #ifndef _WIN32
   struct timespec ts;
   ts.tv_sec = millis / 1000;
   ts.tv_nsec = (millis % 1000) * 1000000;
   nanosleep(&ts, NULL);
   #else
   Sleep(millis);
   #endif
}

static long long microtime(void)
{
   #ifndef _WIN32
   struct timespec ts;
   clock_gettime(CLOCK_MONOTONIC, &ts);
   return ts.tv_sec * 1000000LL + ts.tv_nsec / 1000;
   #else
   LARGE_INTEGER freq, count;
   QueryPerformanceFrequency(&freq);
   QueryPerformanceCounter(&count);
   return count.QuadPart / freq.QuadPart * 1000000LL + count.QuadPart % freq.QuadPart * 1000000LL / freq.QuadPart;
   #endif
}

int main(int argc, char** argv)
{
   /* The game counts in steps of 1/60 s (energy rate, round timer, network
      timeouts). Step on a wall clock instead of once per rendered frame: vsync
      isn't a reliable clock (macOS stops blocking on swap for hidden windows,
      and the actual refresh rate isn't always 60 Hz). */
   const long long stepTime = 1000000 / 60;
   const int maxSteps = 5;
   long long nextStep, now;
   int steps;

   srand(time(0));
   config(&argc, argv);

   initNetwork();
   initSimulation();
   initDisplay(&argc, argv);
   nextStep = microtime();

   for(;;)
   {
      if(conf.fastmode)
      {
         steps = 100;
      }
      else if(conf.throttle > 0)
      {
         millisleep(conf.throttle);
         steps = 1;
         nextStep = microtime();
      }
      else
      {
         now = microtime();
         if(now < nextStep)
         {
            millisleep((nextStep - now + 999) / 1000);
            continue;
         }
         steps = (now - nextStep) / stepTime + 1;
         if(steps > maxSteps)
         {
            /* stalled (window drag, system sleep): drop the backlog instead of fast-forwarding */
            steps = 1;
            nextStep = now;
         }
         nextStep += steps * stepTime;
      }

      while(steps--)
      {
         stepNetwork();
         stepSimulation();
      }
      stepDisplay();
   }

   return 0;
}
