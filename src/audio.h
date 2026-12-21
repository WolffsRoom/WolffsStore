#ifndef WS_AUDIO_H
#define WS_AUDIO_H

/* Sintetizador chiptune com os mesmos sons do site (pulso 12,5/25/50%,
 * triângulo, ruído e eco). Os nomes são os mesmos do template do site. */

void audio_init(void);
void audio_start_music_after_first_frame(void); /* libera a música só após o primeiro frame da tela inicial */
void audio_set_enabled(int on);   /* efeitos sonoros */
int audio_enabled(void);
/* IDs 0..4 retain saved preferences; 5 Darkness (default), 6 Dawn. */
#define AUDIO_OST_COUNT 7
void audio_set_ost_mode(int mode);
int audio_ost_mode(void);
void audio_ost_refresh_clock(void);
void audio_set_music(int on);     /* música de fundo (chiptune em loop) */
int audio_music(void);
void sfx(const char *name);
void sfx_letter(int i);  /* notas das letras do logo (hovL) */
void sfx_mos(int k);     /* depixelização da capa (mos0..7) */

#endif
