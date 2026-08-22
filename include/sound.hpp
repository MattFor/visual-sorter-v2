//
// Created by MattFor on 31.03.2025.
//

#ifndef SOUND_HPP
#define SOUND_HPP

/**
 * Opens the audio device. Returns false if audio is unavailable, in which case
 * playTone() stays a no-op and the visualiser simply runs silently.
 */
bool audio_init();

// Closes the audio device. Safe to call even when audio_init() failed.
void audio_shutdown();

/**
 * Tones are pitched by where the value sits inside the array's range, so a small
 * array of small numbers sweeps the same octaves as a large one. Call this
 * whenever the data set changes; a degenerate range is ignored.
 */
void audio_set_value_range(float minimum, float maximum);

/**
 * Plays a short tone for @p value. A negative @p duration_ms means "muted" and
 * is how the sorting algorithms disable sound, so it is always safe to call.
 * Never blocks: tones are mixed into the playback queue and are dropped once
 * enough audio is already pending, which keeps the sound in step with the
 * animation instead of lagging further behind on every swap.
 */
void playTone(float value, int duration_ms);
void playTone(int value, int duration_ms);

#endif // SOUND_HPP
