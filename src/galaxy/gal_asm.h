/* The assembler half of GALAXY. STRONGLY SUPPORTED: it was assembler in the original. Its functions stand without padding between them, use
 * `enter`, `loop` and pushad, and always have the one of two equal encodings between registers that VC5 does not choose.
 * As in unpack.c they are naked functions here; gal_gas.s has those that VC5's __asm cannot say.
 * Between themselves these functions pass values in registers: ebx is the channel, as a distance from the first one. */
#include "galaxy.h"

#define ASM_FILE __declspec(naked)
#define CH gal_channels_45b2fc[ebx]
#pragma warning(disable: 4035)  /* no return: it is in eax */

extern void *gal_fx_44e7cc[16];                 /* the effects of a MOD file */
extern void *gal_fx_e_44e80c[16];               /* and those of effect E */
extern short *gal_waves_44e84c[4];              /* sine, falling ramp, square, sine */
extern unsigned short gal_notes_down_44e85c[16];/* 2^(-n/12), * 32768 */
extern unsigned short gal_tunes_44e87c[16];     /* rate for each of the 16 tunes, * 32768 */
extern unsigned short gal_periods_44ea1e[768];  /* for periods in equal steps: 2^(n/768), * 32768 */
extern unsigned short gal_rates_44f01e[120];    /* period of each note, for the others */
extern unsigned short gal_curve_44f10e[65];     /* how loud each volume is */
extern char gal_between_44f1a0[16];             /* weights between two samples */
extern int gal_echo_45cef8;                     /* the settings of the echo */

extern void gal_period_4361d0(void);
extern void gal_set_rate_436232(void);
extern void gal_event_4362a3(void);
extern void gal_row_436527(void);
extern void gal_effects_4367f4(void);
extern void gal_envelopes_43703b(void);
extern void gal_volumes_4372a6(void);
extern void gal_stream_43733f(void);
extern void gal_tick_437471(void);
extern void gal_fx_0_arpeggio_43683e(void);
extern void gal_fx_1_up_43688e(void);
extern void gal_fx_2_down_4368d8(void);
extern void gal_fx_3_to_6_436922(void);
extern void gal_fx_7_tremolo_436a8a(void);
extern void gal_fx_8_pan_436b1d(void);
extern void gal_fx_9_offset_436b47(void);
extern void gal_fx_a_volume_slide_436b99(void);
extern void gal_fx_b_jump_436bdb(void);
extern void gal_fx_c_volume_436c17(void);
extern void gal_fx_d_break_436c3e(void);
extern void gal_fx_e_436c6f(void);
extern void gal_fx_f_speed_436c80(void);
extern void gal_fx_e0_436cd1(void);
extern void gal_fx_e1_up_436cd2(void);
extern void gal_fx_e2_down_436d1b(void);
extern void gal_fx_e3_glissando_436d64(void);
extern void gal_fx_e4_vibrato_wave_436d7b(void);
extern void gal_fx_e5_tune_436da7(void);
extern void gal_fx_e6_loop_436dd8(void);
extern void gal_fx_e7_tremolo_wave_436e2c(void);
extern void gal_fx_e8_pan_436e58(void);
extern void gal_fx_e9_again_436e6c(void);
extern void gal_fx_ea_louder_436ea7(void);
extern void gal_fx_eb_softer_436edf(void);
extern void gal_fx_ec_cut_436f17(void);
extern void gal_fx_ed_delay_436f3e(void);
extern void gal_fx_ee_wait_43701e(void);
extern void gal_fx_ef_43703a(void);
extern void gal_tables_43769d(void);
extern void gal_buffer_437759(void);
extern void gal_next_buffer_4377da(void);
extern void gal_build_43782e(void);
extern void gal_mix_4378c4(void);
extern void gal_mix_echo_437b7f(void);
extern void gal_convert_437e4a(void);
extern void gal_unconvert_437fa5(void);
extern void gal_mono_43cb60(void);
extern void gal_stereo_43ce92(void);
extern void gal_echo_43d7bf(void);
extern void gal_out_43d950(void);
extern void gal_mmx_mixer_43df70(void);
extern void gal_mmx_echo_43e3b6(void);
extern void gal_mmx_out_43e4ec(void);
