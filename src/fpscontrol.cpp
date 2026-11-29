// fpscontrol.cpp: the control of the frame rate (fpscontrol.h).
//
// The unit runs from 0x7d2b80 to 0x7d3440, in front of main.cpp; its global
// is the control (0xaf5a78). Its functions follow the order of their
// decorated names: the instance of Clamp (`??$`, below), the constructor,
// the destructors, then the methods: averageFrames to now in front of
// setFrameRateFromOptions and setFrameTime, setTicksPerSecond to startTick
// behind them. The method names are ours; the order bounds them.
//
// In it but not written here: the deleting destructor (0x7d2d60), which the
// compiler writes. Everything else in the unit is written here, the clamp
// of a double between two ints (0x7d2b80, Clamp of engine/core/clamp.h)
// claimed from its template.

#include "fpscontrol.h"

#include <string.h>

#include <windows.h>

#include "Decomp/Placeholders.h"
#include "engine/core/clamp.h"
#include "engine/strings/strings.h"
#include "engine/ui/screenpanel.h"
#include "engine/ui/screenstack.h"
#include "game/game.h"

// Defined here.

FpsControl *g_fpsControl;

extern const int g_defaultFrameRate = 60;
extern const int g_minimumFrameRate = 10;
extern const int g_unlimitedFrameTime = 10000;
extern const int g_defaultCameraAcceleration = 100;

// The highest frame rate the option may ask for (0x9e0684).
static const int s_maximumFrameRate = 1000;

// 0x7d2b80
template
double Clamp<double, int>(const double &value, const int &low, const int &high);

// 0x7d2bf0
FpsControl::FpsControl()
    : m_tickTime(1.0 / 20.0),
      m_updateInterval(1.0 / 120.0),
      m_redrawInterval(1.0 / 10.0),
      m_ticksPerSecond(1.0 / m_tickTime),
      m_lastFrameTime(0.0),
      m_lastTickTime(0.0),
      m_lastFrameInterval(0.0),
      m_drawTime(0.0),
      m_averageDrawTime(0.0),
      m_tickWork(0.0),
      m_averageTickWork(0.0),
      m_updateWork(0.0),
      m_averageUpdateWork(0.0),
      m_longestFrameTime(0.0),
      m_frameTimeSum(0.0),
      m_drawTimeSum(0.0),
      m_tickWorkSum(0.0),
      m_updateWorkSum(0.0),
      m_framesCounted(0),
      m_framesPerAverage(0),
      m_ticksCounted(0),
      m_updatesCounted(0),
      m_framesPerSecond(0.0),
      unk_0xf0(0),
      m_gameScreenShown(false),
      m_drawing(false),
      m_redrawHalfway(false),
      unk_0xf7(false),
      m_firstGameFrameTime(0.0),
      unk_0x100(true)
{
    QueryPerformanceFrequency(&m_frequency);
    m_secondsPerTick = 1.0 / m_frequency.QuadPart;
    QueryPerformanceCounter(&m_drawStart);
    m_shown = m_drawStart;
    m_redrawStart = m_drawStart;
    m_tickStart = m_drawStart;
    m_frameStart = m_drawStart;
    setFrameRateFromOptions();
    unk_0xe8 = 0;
    g_fpsControl = this;
}

// 0x7d2d40, 0x7d2d60 (deleting)
FpsControl::~FpsControl()
{
    g_fpsControl = NULL;
}

// 0x7d2d90
void FpsControl::averageFrames()
{
    if (m_framesCounted >= m_framesPerAverage) {
        m_framesCounted = 0;
        double framesPerSecond = 1.0 / (m_frameTimeSum / (float)m_framesPerAverage * 60.0) * 60.0;
        m_framesPerSecond = framesPerSecond;
        m_averageDrawTime = m_drawTimeSum / m_framesPerAverage;
        m_frameTimeSum = 0.0;
        m_drawTimeSum = 0.0;
        m_longestFrameTime = m_lastFrameTime;
        g_game->updateFrameRate(framesPerSecond);
    }
    m_framesCounted++;
    m_frameTimeSum += g_fpsControl->m_lastFrameTime;
    m_drawTimeSum += m_drawTime;
}

// 0x7d2e90
double FpsControl::getSecondsSinceDraw()
{
    QueryPerformanceCounter(&m_now);
    return (double)(m_now.QuadPart - m_shown.QuadPart) * m_secondsPerTick;
}

// 0x7d2ed0
double FpsControl::getSecondsSinceFrame()
{
    QueryPerformanceCounter(&m_now);
    return (double)(m_now.QuadPart - m_frameStart.QuadPart) * m_secondsPerTick;
}

// 0x7d2f10
double FpsControl::getSecondsSinceRedraw()
{
    return (double)(m_now.QuadPart - m_redrawStart.QuadPart) * m_secondsPerTick;
}

// 0x7d2f50
double FpsControl::getSecondsSinceTick()
{
    QueryPerformanceCounter(&m_now);
    return (double)(m_now.QuadPart - m_tickStart.QuadPart) * m_secondsPerTick;
}

// 0x7d2f90
void FpsControl::markDrawn()
{
    m_drawing = false;
    QueryPerformanceCounter(&m_now);
    m_drawTime += (double)(m_now.QuadPart - m_shown.QuadPart) * m_secondsPerTick;
    averageFrames();
}

// 0x7d2fe0
void FpsControl::measureFrame()
{
    double work = (double)(m_now.QuadPart - m_frameStart.QuadPart) * m_secondsPerTick;
    m_updateWork = work;
    if (m_updatesCounted >= 120) {
        m_averageUpdateWork = m_updateWorkSum / 120.0;
        m_updatesCounted = 0;
        m_updateWorkSum = 0.0;
    }
    m_updatesCounted++;
    m_updateWorkSum += work;
}

// 0x7d3050
void FpsControl::measureTick()
{
    QueryPerformanceCounter(&m_now);
    double work = (double)(m_now.QuadPart - m_tickStart.QuadPart) * m_secondsPerTick;
    m_tickWork = work;
    if (m_ticksCounted >= m_ticksPerSecond) {
        m_averageTickWork = m_tickWorkSum / m_ticksPerSecond;
        m_ticksCounted = 0;
        m_tickWorkSum = 0.0;
    }
    m_ticksCounted++;
    m_tickWorkSum += work;
}

// 0x7d30e0
float FpsControl::normalSpeedRatio()
{
    return (float)(20.0 / m_ticksPerSecond);
}

// 0x7d3100
double FpsControl::now()
{
    QueryPerformanceCounter(&m_now);
    return (double)m_now.QuadPart * m_secondsPerTick;
}

// 0x7d3140
void FpsControl::setFrameRateFromOptions()
{
    int framesPerSecond = g_registryOptions->getNumberOption(0);
    framesPerSecond = Min(framesPerSecond, s_maximumFrameRate);
    if (framesPerSecond > 0.0)
        setFrameTime(1.0 / framesPerSecond);
    else
        setFrameTime(10000.0);
}

// 0x7d31c0
void FpsControl::setFrameTime(double frameTime)
{
    m_frameTime = frameTime;
    unsigned int framesPerSecond = static_cast<unsigned int>(1.0 / frameTime);
    m_frameTimeSum = 0.0;
    m_framesPerAverage = framesPerSecond >> 1;
    m_framesCounted = 0;
    m_longestFrameTime = m_lastFrameTime;
}

// 0x7d3210
void FpsControl::setTicksPerSecond(double ticksPerSecond)
{
    m_ticksPerSecond = Clamp(ticksPerSecond, 1, 240);
    m_tickTime = 1.0 / m_ticksPerSecond;
}

// 0x7d3260
void FpsControl::showFrame(LARGE_INTEGER drawEnd)
{
    LARGE_INTEGER previous = m_shown;
    QueryPerformanceCounter(&m_now);
    m_shown = m_now;
    m_lastFrameTime = (double)(m_now.QuadPart - previous.QuadPart) * m_secondsPerTick;
    if (m_lastFrameTime > m_longestFrameTime)
        m_longestFrameTime = m_lastFrameTime;
    m_drawTime = (double)(drawEnd.QuadPart - m_drawStart.QuadPart) * m_secondsPerTick;
    if (g_screenStack->getTop() != NULL) {
        bool gameScreen = strcmp(g_screenStack->getTop()->m_name.cString(), "Game Screen") == 0;
        if (gameScreen && !m_gameScreenShown)
            m_firstGameFrameTime = (double)(m_shown.QuadPart - previous.QuadPart) * m_secondsPerTick;
        m_gameScreenShown = gameScreen;
    }
    else
        m_gameScreenShown = false;
}

// 0x7d3380
void FpsControl::startDraw()
{
    QueryPerformanceCounter(&m_drawStart);
    m_drawing = true;
}

// 0x7d33a0
void FpsControl::startFrame()
{
    double interval = (double)(m_now.QuadPart - m_frameStart.QuadPart) * m_secondsPerTick;
    m_frameStart = m_now;
    m_lastFrameInterval = interval;
}

// 0x7d33e0
void FpsControl::startRedraw()
{
    m_redrawStart = m_now;
    m_redrawHalfway = false;
}

// 0x7d3400
void FpsControl::startTick()
{
    double interval = (double)(m_now.QuadPart - m_tickStart.QuadPart) * m_secondsPerTick;
    m_tickStart = m_now;
    m_lastTickTime = interval;
}
