#ifndef _BS_LOOP_H_
#define _BS_LOOP_H_

#include "platformdefs.h"

typedef enum {
    LOOP_SESSION_ERROR = -1,
    LOOP_SESSION_CONTINUE = 0,
    LOOP_SESSION_EARLY_EXIT = 1,
    LOOP_SESSION_GAME_EXIT = 2,
    LOOP_SESSION_GAME_CHANGE = 3
} LoopSessionResult;

char** extractRunnerArguments(char* rawArguments);
int loop(CommandLineArgs args, const char *argv0);

LoopSessionResult loopSessionBegin(const CommandLineArgs* args, const char* argv0);
LoopSessionResult loopSessionStartGame(void);
LoopSessionResult loopSessionStepFrame(void);
LoopSessionResult loopSessionPrepareGameChange(void);
void loopSessionStop(void);
bool loopSessionIsActive(void);
Runner* loopSessionGetRunner(void);

void freeCommandLineArgs(CommandLineArgs* args);

#endif
