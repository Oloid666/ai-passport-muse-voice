/*
 * AI Passport Muse voice (unofficial). Licensed under the Apache License,
 * Version 2.0; see LICENSE.
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Now and then a reconnect leaves something of its own in the middle of the biggest piece of free memory. As much is
 * free as ever, but in pieces too small for a reply's speech beside Link's records, and it stays so until the next
 * reconnect, an hour later. All on Link's session task. */

/* Where that comes from: a connection made while the request that wakes the VM is still open lies behind that request's
 * memory, and splits it when it's freed. So before connecting again Link waits for the wake to end, a few seconds at
 * most. True: wait 20 ms more, ms so far. */
bool muse_tidy_wait(bool waking, int ms);

/* A session's loop starts; waking: a wake is still going on. */
void muse_tidy_session(bool waking);

/* And if it's in pieces all the same, then while nothing goes on Link connects once more, which nearly always mends
 * it. */
/* Each turn of the loop; busy: something is being asked for or answered. True: end the session now, to connect
 * again. */
bool muse_tidy_due(bool busy);

/* Muse asleep: the edge has no way to it, and refuses each connection, until its owner opens the Muse app (the API lets
 * no device wake it). A restart looks the same, so it's only taken for asleep once refused for half a minute. */
/* How a connection's upgrade went. */
void muse_asleep_note(bool refused);
/* On any task. */
bool muse_asleep(void);

#ifdef __cplusplus
}
#endif
