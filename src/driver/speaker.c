#include "header/driver/speaker.h"
#include "header/cpu/portio.h"

void speaker_play_sound(uint32_t frequency) {
    uint32_t div;
    uint8_t tmp;
 
    div = 1193180 / frequency;
    
    out(0x43, 0xB6);
    out(0x42, (uint8_t) (div) );
    out(0x42, (uint8_t) (div >> 8));
 
    tmp = in(0x61);
    if (tmp != (tmp | 3)) {
        out(0x61, tmp | 3);
    }
}
 
void speaker_nosound() {
    uint8_t tmp = in(0x61) & 0xFC;
    out(0x61, tmp);
}
 
void speaker_beep() {
    speaker_play_sound(500); 
    for (volatile int i = 0; i < 5000000; i++); 
    speaker_nosound();
}

void speaker_tone(uint32_t frequency, uint32_t duration) {
    if (frequency > 0) {
        speaker_play_sound(frequency);
    }
    
    for (volatile uint32_t i = 0; i < duration * 200000; i++); 
    
    if (frequency > 0) {
        speaker_nosound();
    }
}
