#pragma once
#include <stdbool.h>
extern bool speaker_on; extern int volume;
static inline bool muse_settings_speaker_on(void) { return speaker_on; }
static inline int muse_settings_volume(void) { return volume; }
