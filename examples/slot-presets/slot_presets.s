/* slot presets: what needs the registers by hand. No instruction of the firmware is in this file. */
.text
.align 2

/* The observer's functions that are the unit's own: the same function of the unit's observer, on it. */
.type slot_presets_pass_0, STT_FUNC
slot_presets_pass_0:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 0];
    JUMP (P1);
.size slot_presets_pass_0, .-slot_presets_pass_0
.type slot_presets_pass_1, STT_FUNC
slot_presets_pass_1:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 4];
    JUMP (P1);
.size slot_presets_pass_1, .-slot_presets_pass_1
.type slot_presets_pass_2, STT_FUNC
slot_presets_pass_2:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 8];
    JUMP (P1);
.size slot_presets_pass_2, .-slot_presets_pass_2
.type slot_presets_pass_3, STT_FUNC
slot_presets_pass_3:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 12];
    JUMP (P1);
.size slot_presets_pass_3, .-slot_presets_pass_3
.type slot_presets_pass_4, STT_FUNC
slot_presets_pass_4:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 16];
    JUMP (P1);
.size slot_presets_pass_4, .-slot_presets_pass_4
.type slot_presets_pass_5, STT_FUNC
slot_presets_pass_5:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 20];
    JUMP (P1);
.size slot_presets_pass_5, .-slot_presets_pass_5
.type slot_presets_pass_6, STT_FUNC
slot_presets_pass_6:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 24];
    JUMP (P1);
.size slot_presets_pass_6, .-slot_presets_pass_6
.type slot_presets_pass_7, STT_FUNC
slot_presets_pass_7:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 28];
    JUMP (P1);
.size slot_presets_pass_7, .-slot_presets_pass_7
.type slot_presets_pass_8, STT_FUNC
slot_presets_pass_8:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 32];
    JUMP (P1);
.size slot_presets_pass_8, .-slot_presets_pass_8
.type slot_presets_pass_9, STT_FUNC
slot_presets_pass_9:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 36];
    JUMP (P1);
.size slot_presets_pass_9, .-slot_presets_pass_9
.type slot_presets_pass_11, STT_FUNC
slot_presets_pass_11:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 44];
    JUMP (P1);
.size slot_presets_pass_11, .-slot_presets_pass_11
.type slot_presets_pass_14, STT_FUNC
slot_presets_pass_14:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 56];
    JUMP (P1);
.size slot_presets_pass_14, .-slot_presets_pass_14
.type slot_presets_pass_15, STT_FUNC
slot_presets_pass_15:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 60];
    JUMP (P1);
.size slot_presets_pass_15, .-slot_presets_pass_15
.type slot_presets_pass_16, STT_FUNC
slot_presets_pass_16:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 64];
    JUMP (P1);
.size slot_presets_pass_16, .-slot_presets_pass_16
.type slot_presets_pass_17, STT_FUNC
slot_presets_pass_17:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 68];
    JUMP (P1);
.size slot_presets_pass_17, .-slot_presets_pass_17
.type slot_presets_pass_18, STT_FUNC
slot_presets_pass_18:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 72];
    JUMP (P1);
.size slot_presets_pass_18, .-slot_presets_pass_18
.type slot_presets_pass_19, STT_FUNC
slot_presets_pass_19:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 76];
    JUMP (P1);
.size slot_presets_pass_19, .-slot_presets_pass_19
.type slot_presets_pass_20, STT_FUNC
slot_presets_pass_20:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 80];
    JUMP (P1);
.size slot_presets_pass_20, .-slot_presets_pass_20
.type slot_presets_pass_21, STT_FUNC
slot_presets_pass_21:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 84];
    JUMP (P1);
.size slot_presets_pass_21, .-slot_presets_pass_21
.type slot_presets_pass_22, STT_FUNC
slot_presets_pass_22:
    P1.H = slot_presets_real;
    P1.L = slot_presets_real;
    R0 = [P1];
    P1 = R0;
    P1 = [P1];
    P1 = [P1 + 88];
    JUMP (P1);
.size slot_presets_pass_22, .-slot_presets_pass_22

.section .rodata
.balign 4
.global slot_presets_observer_table
.type slot_presets_observer_table, STT_OBJECT
slot_presets_observer_table:
    .long slot_presets_pass_0
    .long slot_presets_pass_1
    .long slot_presets_pass_2
    .long slot_presets_pass_3
    .long slot_presets_pass_4
    .long slot_presets_pass_5
    .long slot_presets_pass_6
    .long slot_presets_pass_7
    .long slot_presets_pass_8
    .long slot_presets_pass_9
    .long slot_presets_pick
    .long slot_presets_pass_11
    .long slot_presets_delete_folder
    .long slot_presets_delete
    .long slot_presets_pass_14
    .long slot_presets_pass_15
    .long slot_presets_pass_16
    .long slot_presets_pass_17
    .long slot_presets_pass_18
    .long slot_presets_pass_19
    .long slot_presets_pass_20
    .long slot_presets_pass_21
    .long slot_presets_pass_22
.size slot_presets_observer_table, .-slot_presets_observer_table

/* The rooms: zeroed data, which the loader fills with the instructions our jumps displace and a jump back. */
.section .bss
.balign 4
.global slot_presets_room_slots
.type slot_presets_room_slots, STT_OBJECT
slot_presets_room_slots:
.global slot_presets_room_slots_synth
.type slot_presets_room_slots_synth, STT_OBJECT
slot_presets_room_slots_synth:
    .space 16
.size slot_presets_room_slots_synth, .-slot_presets_room_slots_synth
.global slot_presets_room_slots_drum
.type slot_presets_room_slots_drum, STT_OBJECT
slot_presets_room_slots_drum:
    .space 16
.size slot_presets_room_slots_drum, .-slot_presets_room_slots_drum
.size slot_presets_room_slots, .-slot_presets_room_slots
.global slot_presets_room_sounds
.type slot_presets_room_sounds, STT_OBJECT
slot_presets_room_sounds:
.global slot_presets_room_sounds_synth
.type slot_presets_room_sounds_synth, STT_OBJECT
slot_presets_room_sounds_synth:
    .space 16
.size slot_presets_room_sounds_synth, .-slot_presets_room_sounds_synth
.global slot_presets_room_sounds_drum
.type slot_presets_room_sounds_drum, STT_OBJECT
slot_presets_room_sounds_drum:
    .space 16
.size slot_presets_room_sounds_drum, .-slot_presets_room_sounds_drum
.size slot_presets_room_sounds, .-slot_presets_room_sounds
.global slot_presets_room_tick
.type slot_presets_room_tick, STT_OBJECT
slot_presets_room_tick:
    .space 16
.size slot_presets_room_tick, .-slot_presets_room_tick
.global slot_presets_room_save
.type slot_presets_room_save, STT_OBJECT
slot_presets_room_save:
    .space 16
.size slot_presets_room_save, .-slot_presets_room_save

/* The MTP mode, two places, each an 8-byte jump that lands here with the registers as the firmware left them.
 *   0x8fcaf6dc   the builder of a tape's folder, before its first file: the load of an address into R2. R7 is the folder's
 *                node, R4 the tape's number from 1; R4 to R7 are kept by the C function. R0 is loaded anew behind it.
 *   0x8fcbbb08   the search of a tape folder's file by its name, before the second comparison: the load of an address into
 *                R1. R6 is the folder's behaviour, R7 the name, R5 used later: all three kept by the C function. The frame
 *                holds 12 bytes for calls. With an object the stub leaves the search as the firmware's own ways out do. */
.section .text
.align 2
.global slot_presets_builder
.type slot_presets_builder, STT_FUNC
slot_presets_builder:
    R0 = R7;
    R1 = R4;
    CALL slot_presets_shown;
    R2.H = 0x8490;
    R2.L = 0xfca8;
    P2.H = 0x8fca;
    P2.L = 0xf6e4;
    JUMP (P2);
.size slot_presets_builder, .-slot_presets_builder
.global slot_presets_search
.type slot_presets_search, STT_FUNC
slot_presets_search:
    R0 = R6;
    R1 = R7;
    CALL slot_presets_found;
    CC = R0 == 0;
    IF CC JUMP .Lsearch_on;
    SP += 0xc;
    (R7:5) = [SP++];
    UNLINK;
    RTS;
.Lsearch_on:
    R1.H = 0x8491;
    R1.L = 0xa2f4;
    P2.H = 0x8fcb;
    P2.L = 0xbb10;
    JUMP (P2);
.size slot_presets_search, .-slot_presets_search
