#ifndef _SPEAKER_H
#define _SPEAKER_H

#include <stdint.h>

/**
 * Membunyikan speaker dengan frekuensi tertentu (Hz)
 * @param frequency Frekuensi suara (contoh: 440 untuk nada A)
 */
void speaker_play_sound(uint32_t frequency);

/**
 * Mematikan speaker
 */
void speaker_nosound();

/**
 * Bunyi 'beep' pendek
 */
void speaker_beep();

void speaker_tone(uint32_t frequency, uint32_t duration);

#endif