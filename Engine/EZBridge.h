// EZBridge.h -- runs the EZScoring command engine inside the app
#ifndef EZBRIDGE_H
#define EZBRIDGE_H
// Runs the engine until it quits. Reads commands from inFd, writes output to
// outFd, and works in workdir with HOME set to home. Returns the engine's exit code.
int ez_run(const char *workdir, const char *home, int inFd, int outFd);
#endif
