#pragma once
#include <nds/ndstypes.h>
// libtwl and libnds both declare the interrupt registers. Pull libtwl's
// declaration in first and forget it, so a later libnds header can define the
// same names without a redefinition warning, and libtwl's own header (already
// consumed above) stays quiet when other includes reach it again.
#include <libtwl/rtos/rtosIrq.h>
#undef REG_IME
#undef REG_IE
#undef REG_IF
#include "fat/ff.h"

#ifdef __cplusplus

#include "core/math/fixed.h"
#include "core/math/SinTable.h"
#include "globalHeap.h"
#include "services/process/ProcessManager.h"
#include "VBlank.h"
#include "logger/ILogger.h"
#include "core/TickCounter.h"
#include "rng/RandomGenerator.h"

extern ProcessManager gProcessManager;
extern ILogger* gLogger;
extern RandomGenerator* gRandomGenerator;

#define MAX_COMPILED_LOG_LEVEL  LogLevel::All

#define LOG_FATAL(...) if (LogLevel::Fatal < MAX_COMPILED_LOG_LEVEL) gLogger->Log(LogLevel::Fatal, __VA_ARGS__)
#define LOG_ERROR(...) if (LogLevel::Error < MAX_COMPILED_LOG_LEVEL) gLogger->Log(LogLevel::Error, __VA_ARGS__)
#define LOG_WARNING(...) if (LogLevel::Warning < MAX_COMPILED_LOG_LEVEL) gLogger->Log(LogLevel::Warning, __VA_ARGS__)
#define LOG_INFO(...) if (LogLevel::Info < MAX_COMPILED_LOG_LEVEL) gLogger->Log(LogLevel::Info, __VA_ARGS__)
#define LOG_DEBUG(...) if (LogLevel::Debug < MAX_COMPILED_LOG_LEVEL) gLogger->Log(LogLevel::Debug, __VA_ARGS__)
#define LOG_TRACE(...) if (LogLevel::Trace < MAX_COMPILED_LOG_LEVEL) gLogger->Log(LogLevel::Trace, __VA_ARGS__)

#endif

extern FATFS gFatFs;
