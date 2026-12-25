/*
 * Block audio filters for an ADSP-21xxx SHARC.
 *
 *   fir_block     N-tap FIR filter over a block of samples
 *   biquad_block  cascade of second-order IIR sections
 *   peak_meter    largest magnitude and number of clipped samples
 *   fir_fixed     fractional fixed-point FIR using the multiplier
 */

.file "audio_filters.dsp";
.precision = 40;
.round_nearest;

.global fir_init, fir_block;
.global biquad_init, biquad_block;
.global peak_meter, fir_fixed;
.extern input_buffer, output_buffer;
.weak overflow_hook;

// ---------------------------------------------------------------- data

.section /dm seg_dmda;
.var block_length = 64;
.var taps = 32;
.var sections = 4;
.var fir_state[32];
.var biquad_state[8];
.var peak_value;
.var clip_count;
.var write_pointer;
.var banner[] = "SHARC filters";
.var dither[4] = 0x0001, 0x0003, 0x0007, b#1111;
.segment /dm/zero_init seg_zero;
.var scratch[256];
.var frame_counter;
.endseg;

.section /pm seg_pmda;
.var fir_coefficients[32] = {
    0.0012, -0.0031, -0.0084, -0.0061,  0.0122,  0.0322,  0.0211, -0.0326,
   -0.0900, -0.0636,  0.0803,  0.2852,  0.4302,  0.4302,  0.2852,  0.0803,
   -0.0636, -0.0900, -0.0326,  0.0211,  0.0322,  0.0122, -0.0061, -0.0084,
   -0.0031,  0.0012,  0.0000,  0.0000,  0.0000,  0.0000,  0.0000,  0.0000 };

// b0, b1, b2, a1, a2 for each section
.var biquad_coefficients[20] =
    0.2066, 0.4131, 0.2066, -0.3695, 0.1958,
    0.2929, 0.5858, 0.2929,  0.0000, 0.1716,
    1.0000, -1.618, 1.0000, -1.5210, 0.9025,
    0.9500, -1.900, 0.9500, -1.8900, 0.9100;

// ---------------------------------------------------------------- code

.section /pm seg_pmco;

/* Clear the delay line and set up the circular buffers. */
fir_init:
    b0 = fir_state;
    l0 = length(fir_state);
    m0 = 1;
    b8 = fir_coefficients;
    l8 = @fir_coefficients;
    m8 = 1;
    r0 = r0 xor r0;
    lcntr = 32, do fir_clear until lce;
fir_clear:
        dm(i0, m0) = r0;
    rts;

/*
 * f0 = input sample, f8 = accumulator, f12 = product
 * i1 -> input block, i2 -> output block, r4 = block length
 */
fir_block:
    bit set mode1 0x00001000;
    nop;
    i1 = input_buffer;
    i2 = output_buffer;
    m1 = 1;
    l1 = 0;
    l2 = 0;
    r4 = dm(block_length);
    lcntr = r4, do fir_sample_end until lce;
        f0 = dm(i1, m1);
        dm(i0, m0) = f0;
        f8 = f8 - f8;
        f12 = f12 - f12;
        f0 = dm(i0, m0), f4 = pm(i8, m8);
        lcntr = 31, do fir_tap_end until lce;
fir_tap_end:
            f12 = f0 * f4, f8 = f8 + f12, f0 = dm(i0, m0);
        f12 = f0 * f4, f8 = f8 + f12;
        f8 = f8 + f12;
        f8 = clip f8 by f15;
fir_sample_end:
        dm(i2, m1) = f8;
    bit clr mode1 0x00001000;
    rts (db);
    nop;
    nop;

biquad_init:
    i3 = biquad_state;
    l3 = 0;
    m3 = 1;
    r1 = pass r0;
    r1 = 0;
    lcntr = 8, do biquad_clear until lce;
biquad_clear:
        dm(i3, m3) = r1;
    rts;

/* Direct form II transposed, one section after the other. */
biquad_block:
    push sts;
    r4 = dm(block_length);
    i1 = input_buffer;
    i2 = output_buffer;
    lcntr = r4, do biquad_sample_end until lce;
        f8 = dm(i1, m1);
        i9 = biquad_coefficients;
        i3 = biquad_state;
        lcntr = 4, do biquad_section_end until lce;
            f1 = dm(i3, 0);
            f2 = dm(i3, 1);
            f4 = pm(i9, m8);
            f12 = f4 * f8, f4 = pm(i9, m8);
            f9 = f12 + f1;
            f12 = f4 * f8, f4 = pm(i9, m8);
            f1 = f12 + f2;
            f12 = f4 * f8, f5 = pm(i9, m8);
            f2 = pass f12;
            f12 = f5 * f9;
            f1 = f1 - f12;
            f5 = pm(i9, m8);
            f12 = f5 * f9;
            f2 = f2 - f12;
            dm(i3, m3) = f1;
            dm(i3, m3) = f2;
biquad_section_end:
            f8 = pass f9;
biquad_sample_end:
        dm(i2, m1) = f8;
    pop sts;
    rts;

/*
 * r0 = sample, r2 = running peak, r3 = clipped samples
 */
peak_meter:
    i1 = output_buffer;
    r2 = 0;
    r3 = 0;
    r5 = 0x7fff0000;                      // clipping threshold
    r4 = dm(block_length);
    lcntr = r4, do meter_end until lce;
        r0 = dm(i1, m1);
        r1 = abs r0;
        r2 = max(r2, r1);
        comp(r1, r5);
        if lt jump meter_next;
        r3 = r3 + 1;
        call overflow_hook;
meter_next:
        nop;
meter_end:
        r6 = r2 - r5;
    dm(peak_value) = r2;
    dm(clip_count) = r3;
    r7 = leftz r2;                        // headroom in bits
    r8 = lshift r2 by r7;
    r9 = fext r8 by 24:8 (se);
    r10 = fdep r9 by 8:16;
    r10 = r10 or lshift r3 by 4;
    btst r3 by 0;
    if not sz r11 = r11 + 1;
    if eq r12 = r12 - r12;
    rts;

/* Fractional fixed-point FIR, result rounded and saturated. */
fir_fixed:
    mrf = 0;
    mrb = 0;
    r0 = dm(i0, m0), r1 = pm(i8, m8);
    lcntr = 31, do (pc, fixed_tap) until lce;
fixed_tap:
        mrf = mrf + r0 * r1 (ssf), r0 = dm(i0, m0), r1 = pm(i8, m8);
    mrf = mrf + r0 * r1 (ssfr);
    mrf = sat mrf (sf);
    r2 = mr1f;
    r3 = ashift r2 by -1;
    r3 = r3 + 1;
    if av jump fixed_overflow (db);
        modify(i2, 1);
        dm(i2, 0) = r3;
    rts;
fixed_overflow:
    r3 = 0x7fffffff;
    dm(i2, 0) = r3;
    jump (pc, fixed_done);
fixed_done:
    rts;

/* Frame bookkeeping, called once per interrupt. */
frame_tick:
    r0 = dm(frame_counter);
    r0 = r0 + 1;
    dm(frame_counter) = r0;
    r1 = 0x3ff;
    r0 = r0 and r1;
    if ne jump frame_done;
    bit tgl ustat1 0x1;
    flush cache;
frame_done:
    rti;
