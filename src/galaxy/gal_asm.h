/* The assembler half of GALAXY. STRONGLY SUPPORTED: it was assembler in the original. Its functions stand without padding between them, use
 * `enter`, `loop` and pushad, and always have the one of two equal encodings between registers that VC5 does not choose.
 * As in unpack.c they are naked functions here; gal_gas.s has those that VC5's __asm cannot say.
 * Between themselves these functions pass values in registers: ebx is the channel, as a distance from the first one. */
#include "galaxy.h"

#define ASM_FILE __declspec(naked)
#define CH gal_channels[ebx]
#pragma warning(disable: 4035)  /* no return: it is in eax */

extern void *gal_fx[16];                 /* the effects of a MOD file */
extern void *gal_fx_e_44e80c[16];               /* and those of effect E */
extern short *gal_waves[4];              /* sine, falling ramp, square, sine */
extern unsigned short gal_notes_down[16];/* 2^(-n/12), * 32768 */
extern unsigned short gal_tunes[16];     /* rate for each of the 16 tunes, * 32768 */
extern unsigned short gal_periods[768];  /* for periods in equal steps: 2^(n/768), * 32768 */
extern unsigned short gal_rates[120];    /* period of each note, for the others */
extern unsigned short gal_curve[65];     /* how loud each volume is */
extern char gal_between[16];             /* weights between two samples */
extern int gal_echo_45cef8;                     /* the settings of the echo */

extern void gal_period(void);
extern void gal_set_rate(void);
extern void gal_event(void);
extern void gal_row(void);
extern void gal_effects(void);
extern void gal_envelopes(void);
extern void gal_volumes(void);
extern void gal_stream(void);
extern void gal_tick(void);
extern void gal_fx_0_arpeggio(void);
extern void gal_fx_1_up(void);
extern void gal_fx_2_down(void);
extern void gal_fx_3_to_6(void);
extern void gal_fx_7_tremolo(void);
extern void gal_fx_8_pan(void);
extern void gal_fx_9_offset(void);
extern void gal_fx_a_volume_slide(void);
extern void gal_fx_b_jump(void);
extern void gal_fx_c_volume(void);
extern void gal_fx_d_break(void);
extern void gal_fx_e_436c6f(void);
extern void gal_fx_f_speed(void);
extern void gal_fx_e0(void);
extern void gal_fx_e1_up(void);
extern void gal_fx_e2_down(void);
extern void gal_fx_e3_glissando(void);
extern void gal_fx_e4_vibrato_wave(void);
extern void gal_fx_e5_tune(void);
extern void gal_fx_e6_loop(void);
extern void gal_fx_e7_tremolo_wave(void);
extern void gal_fx_e8_pan(void);
extern void gal_fx_e9_again(void);
extern void gal_fx_ea_louder(void);
extern void gal_fx_eb_softer(void);
extern void gal_fx_ec_cut(void);
extern void gal_fx_ed_delay(void);
extern void gal_fx_ee_wait(void);
extern void gal_fx_ef(void);
extern void gal_tables(void);
extern void gal_buffer_437759(void);
extern void gal_next_buffer(void);
extern void gal_build(void);
extern void gal_mix_4378c4(void);
extern void gal_mix_echo(void);
extern void gal_convert(void);
extern void gal_unconvert(void);
extern void gal_mono(void);
extern void gal_stereo(void);
extern void gal_echo_43d7bf(void);
extern void gal_out(void);
extern void gal_mmx_mixer(void);
extern void gal_mmx_echo(void);
extern void gal_mmx_out(void);
