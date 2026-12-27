/*
 * AI Passport Muse voice (unofficial). Licensed under the Apache License,
 * Version 2.0; see LICENSE.
 */
/*
 * Muse's own voice for a reply on a board without PSRAM: the MP3 of a finished
 * message is asked for over Home Link's session, and decoded as it plays.
 * Everything but Link's callback runs on the voice task (muse_chat_link.c).
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Whether the speaker is on and up: with it off, replies are asked for as text. */
bool muse_reply_voice_wanted(void);
/* Starts message `msg`, whose shown text is `len` bytes at `text` (for the caption). False when it can't be said now
 * (not enough memory, Link down): the reply stays text. */
bool muse_reply_voice_start(const char *msg, const char *text, size_t len);
/* Up to n samples at 16 kHz; 0 while there are none. */
size_t muse_reply_voice_read(int16_t *pcm, size_t n);
/* Still asking, or with speech left to play. Also moves the request along. */
bool muse_reply_voice_busy(void);
/* Some of it has been given to play. */
bool muse_reply_voice_started(void);
/* How far into the text the speech is; the whole length once it was all said. */
size_t muse_reply_voice_at(void);
/* Ends it now and gives its memory back. */
void muse_reply_voice_stop(void);
