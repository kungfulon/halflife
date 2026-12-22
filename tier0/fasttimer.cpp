#include <tier0/fasttimer.h>

int64 g_ClockSpeed;
unsigned long g_dwClockSpeed;
double g_ClockSpeedMicrosecondsMultiplier;
double g_ClockSpeedMillisecondsMultiplier;
double g_ClockSpeedSecondsMultiplier;

CClockSpeedInit g_ClockSpeedInit;

int64 g_ulLastCycleSample;
int g_cBadCycleCountReceived;
