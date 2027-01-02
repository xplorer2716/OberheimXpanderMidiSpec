# OBERHEIM MATRIX-12 / XPANDER MIDI SPECIFICATION

> Note: This document is a rework of three old plain text files dealing with the MIDI spec of the Xpander/Matrix-12.
>
> - <http://machines.hyperreal.org/manufacturers/Oberheim/Xpander.Matrix-12/info/Xpander.MIDI-spec.txt>
> - <http://www.soundofmusic.se/files/xpander_usergroup.htm>
> - <http://www.soundofmusic.se/files/xpander_midi_controller_notes.txt>
>
> This rework has been done to get a more human readable and unique set of information. Changes or additional information about the MIDI implementation were added when required. Redundant information between these files has been removed.
>
> The last version of this document is available here:
>
> - <https://github.com/xplorer2716/OberheimXpanderMidiSpec>
>
> The [releases](https://github.com/xplorer2716/OberheimXpanderMidiSpec/releases) hold this document in PDF, and the viewer for Windows.
>
> This document and example source code are released under the GPL V3.0 license.
>
> [*https://github.com/xplorer2716*](https://github.com/xplorer2716) *– April 2024*

This document assumes familiarity with the MIDI 1.0 specification and the operation of the Xpander (or Matrix-12). Unless otherwise stated, all specifications and references to Xpander apply to both Xpander and Matrix-12. For further information on the Xpander refer to the 0berheim Xpander Owner's Manual (Part number 950036).

What was added since 01/01/2027 says how far it can be trusted:

- **measured**: seen on one Xpander, on 12/30/2026 and 01/01/2027, by setting values on its panel and reading its dumps, or by sending messages to it. Nothing was measured on a Matrix-12: a measure made on the Xpander is not a statement about the Matrix-12.
- **documented**: written in the original specification or in an owner's manual.
- **assumed**: deduced from an untested structure. To be checked before any use.

A statement without any of these words comes from the earlier versions of this document.

# Change log

| Date | Change |
| --- | --- |
| 01/02/2027 | Multi patch of the Matrix-12: the [assumed layout](#multi-patch-of-the-matrix-12) now has the single patch of each voice, 243 bytes instead of 219. It comes from one file of unknown origin and is not confirmed: neither size was checked on an instrument. Order of the patches in a full dump: no longer given as ascending. Viewer 2.1: option `--html`, which makes a web page. |
| 01/01/2027 | Multi patches of the Xpander, measured on one instrument: [bulk data format](#multi-patch-of-the-xpander), [messages and delays](#multi-mode-messages-and-delays). Corrections:<br>- the multi patch structure of the Xpander was wrong: it has no detune, and it holds the single patch of each voice and the name;<br>- page 105 is also sent by the Xpander, page 18 is 12H (not 2H);<br>- ECHO also concerns system exclusive messages.<br>Layout tables of the single patch and of the assumed Matrix-12 multi patch. Viewer 2.0, renamed `XpanderPatchViewer` (formerly `XpanderSinglePatchViewer`): multi patches, synthesis, new display. |
| 09/05/2026 | Corrected the Up/Down (0EH) data byte: documented as a bit field, actually two discrete byte values (04H/08H) per the Xplorer reference implementation. |
| 09/04/2026 | Convert to Markdown format |
| 05/27/2024 | Minor updates |
| 08/15/2008 | Program data dump follows and [bulk data format](#bulk-data-format-cc-programming-language) updates.<br>Sample C/C++ source code of a single patch viewer application provided in the archive containing this document.<br>“Xpander MIDI Controller Notes” chapter moved before “MIDI Implementation”. |
| 08/04/2008 | Initial revision. |

**Contents**

- [Change log](#change-log)
- [XPANDER OVERVIEW](#xpander-overview)
  - [MIDI Control](#midi-control)
  - [Page Editing](#page-editing)
  - [Edit Modes](#edit-modes)
  - [Voice Assignment](#voice-assignment)
    - [Zones](#zones)
  - [Master MIDI Page](#master-midi-page)
    - [Controller assignment (Lever 1/2, Pedal 1/2)](#controller-assignment-lever-12-pedal-12)
    - [MIDI Enables](#midi-enables)
    - [Send](#send)
    - [Midi Reset](#midi-reset)
  - [Triggers and Gates](#triggers-and-gates)
- [XPANDER MIDI CONTROLLER NOTES](#xpander-midi-controller-notes)
  - [Pitch Bend](#pitch-bend)
  - [Individualized Vibrato Stored by Patch / Mod Lever](#individualized-vibrato-stored-by-patch--mod-lever)
  - [Single Patch Global Vib (programable enables per patch)](#single-patch-global-vib-programable-enables-per-patch)
  - [Programming Sustain Pedal (Non-MIDI)](#programming-sustain-pedal-non-midi)
  - [Midi Sustain Controller](#midi-sustain-controller)
  - [Velocity](#velocity)
- [IMPLEMENTATION NOTES](#implementation-notes)
  - [Status Bytes](#status-bytes)
  - [Data bytes](#data-bytes)
  - [All Notes Off](#all-notes-off)
  - [Modes](#modes)
  - [Power On Defaults](#power-on-defaults)
  - [Note Off (Status = 1000nnnn / 8xH)](#note-off-status--1000nnnn--8xh)
  - [Note On (Status = 1001nnnn / 9xH)](#note-on-status--1001nnnn--9xh)
  - [Control Change (Status = 1011nnnn / BxH)](#control-change-status--1011nnnn--bxh)
  - [Program Change (Status = 1100nnnn / CxH)](#program-change-status--1100nnnn--cxh)
  - [Channel Pressure (Status = 1101nnnn / DxH)](#channel-pressure-status--1101nnnn--dxh)
  - [Pitch Wheel Change (Status = 1110nnnn / ExH)](#pitch-wheel-change-status--1110nnnn--exh)
  - [System Exclusive (Status = F0H)](#system-exclusive-status--f0h)
  - [Tune Request (Status = F6H)](#tune-request-status--f6h)
  - [EOX (Status = F7H)](#eox-status--f7h)
- [APPENDIX A: MIDI IMPLEMENTATION SUMMARY](#appendix-a-midi-implementation-summary)
  - [Transmitted Data - Channel Voice Messages](#transmitted-data---channel-voice-messages)
    - [Program select](#program-select)
  - [Recognized Receive Data - Channel Voice Messages](#recognized-receive-data---channel-voice-messages)
    - [Note off](#note-off)
    - [Note on](#note-on)
    - [Control Change](#control-change)
    - [Program select](#program-select-1)
    - [Pitch Bend Change](#pitch-bend-change)
  - [Recognized Receive Data - Channel Mode Messages](#recognized-receive-data---channel-mode-messages)
    - [All Note off](#all-note-off)
    - [OMNI off](#omni-off)
    - [OMNI on](#omni-on)
    - [MONO on](#mono-on)
    - [POLY on](#poly-on)
  - [Recognized Receive Data - System messages](#recognized-receive-data---system-messages)
- [APPENDIX B: SYSTEM EXCLUSIVE INFORMATION](#appendix-b-system-exclusive-information)
  - [Transmitted Data - Channel Voice Messages](#transmitted-data---channel-voice-messages-1)
    - [Program data dump follows](#program-data-dump-follows)
    - [Copy](#copy)
    - [Store](#store)
    - [Page edit follows](#page-edit-follows)
    - [Page and subpage select](#page-and-subpage-select)
    - [Programmer mode switches](#programmer-mode-switches)
    - [Up/Down](#updown)
    - [Modulation Edit follows](#modulation-edit-follows)
  - [Recognized Receive Data](#recognized-receive-data)
    - [Program data dump request](#program-data-dump-request)
    - [Program data dump follows](#program-data-dump-follows-1)
    - [All data dump request](#all-data-dump-request)
    - [All data dump request (Matrix-12)](#all-data-dump-request-matrix-12)
    - [Copy](#copy-1)
    - [Display control command](#display-control-command)
    - [Store](#store-1)
    - [Page edit follows](#page-edit-follows-1)
    - [Page and Subpage select](#page-and-subpage-select-1)
    - [Transpose](#transpose)
    - [Programmer mode switches](#programmer-mode-switches-1)
    - [Up/Down](#updown-1)
    - [Modulation edit follows](#modulation-edit-follows-1)
    - [Card select (Matrix-12 only)](#card-select-matrix-12-only)
- [PAGE NUMBER DEFINITION](#page-number-definition)
- [MULTI MODE: MESSAGES AND DELAYS](#multi-mode-messages-and-delays)
  - [Selecting a multi patch or the single patch of a voice](#selecting-a-multi-patch-or-the-single-patch-of-a-voice)
  - [Storing](#storing)
  - [Editing](#editing)
  - [Dumps and requests](#dumps-and-requests)
  - [Delays](#delays)
  - [Differences of the Matrix-12](#differences-of-the-matrix-12)
- [BULK DATA FORMAT (C/C++ programming language)](#bulk-data-format-cc-programming-language)
  - [Single patch](#single-patch)
  - [Multi patch of the Xpander](#multi-patch-of-the-xpander)
  - [Multi patch of the Matrix-12](#multi-patch-of-the-matrix-12)
    - [Help wanted: a dump of a Matrix-12](#help-wanted-a-dump-of-a-matrix-12)
  - [Source code](#source-code)
  - [Demo application: XpanderPatchViewer](#demo-application-xpanderpatchviewer)
- [DECIMAL/HEXADECIMAL/BINARY CONVERSION TABLE (unsigned values)](#decimalhexadecimalbinary-conversion-table-unsigned-values)

# XPANDER OVERVIEW

The Xpander is an unusual musical instrument both in operation and in its MIDI implementation. To understand some of the ramifications of MIDI applied to the Xpander it is necessary to understand certain terms and concepts. This section discusses some of the important concepts and features of the Xpander.

## MIDI Control

It should be mentioned at the start that at the present time almost all functions of the Xpander which are accessible from the front panel may be controlled via MIDI system exclusive data. In addition, every button-press and knob-turn may be transmitted to MIDI. This means that almost every feature described in this document is controllable from MIDI.

The Xpander/Matrix-12 remote editing system is designed so that virtually every action on the front panel is echoed to MIDI, and conversely any action which can be performed at the front panel can also be performed remotely from MIDI.

## Page Editing

The Xpander differs from most synthesizers in the fact that it's voices are separately programmable. This means that there are six independent monophonic synthesizers in one package (twelve in the Matrix-12) that share a common front panel and MIDI interface. More than 1200 controls share the same set of six front panel knobs and switches. This is accomplished by grouping the controls into units called pages. For example, all of the controls for Oscillator 1 are displayed at once when the 'VCO 1 page select" button is pressed. The controls in the PAGE MODIFIER section allow editing of the frequency, detune, pulse width and volume of Oscillator 1. Other pages allow control of the VCF, FM, envelopes, LFOS, transpositions, the MIDI and cassette interfaces, and many other aspects of the Xpander's sound and operation.

## Edit Modes

The Xpander's voices can be operated in several different modes. In Single Patch mode all voices play the same sound. The page select buttons select pages which pertain to the sound of a voice and any modification of the sound is played by all voices. There are 100 single patch programs for storing sounds.

Each stores all information needed to play a sound on one voice. When a single patch is recalled, that sound is copied to all voices. Single patch mode emulates a normal homogenous synthesizer and may be used to create sounds to be used in a multi patch. When using the Xpander merely to double another synthesizer, single patch mode is normally used.

In Multi Patch mode, a different single patch sound can be assigned to each voice. The page select buttons select pages which affect this collection of sounds. Each of the 1 00 multi patch programs will remember the assignment of patches to voices as well as the relative transpositions, panning, volume, and control sources of each voice. So in effect, a single patch remembers a sound, while a multi patch remembers information about a collection of sounds but not the sounds themselves. Multi patch mode must be used when voices are to play different sounds. A multi patch, unlike a single patch, remembers keyboard assignment modes, and must be used when creating patches that play all voices in unison.

A submode of multi patch mode is Patch Edit mode where the Xpander still plays separate sounds on each voice, but the controls affect the sound of one or more voices as though in single patch mode. This submode is useful for editing one or more voices in the context of an entire multi patch.

## Voice Assignment

It is desirable to have completely independent control of each voice by assigning each voice to its own MIDI channel. But it is also necessary to be able to do polyphonic voice assignment so that a note stream may be sent on one channel and the machine will assign voices to those notes as available. The Xpander provides the flexibility to operate in both modes simultaneously and even makes the configuration programmable with a multi patch. This is accomplished by allowing independent assignment of the control source for each voice.

### Zones

Options for control sources are any of the six Control voltage/Gate inputs on the rear panel (Xpander only), any one of the sixteen MIDI channels, or one of three Zones (six Zones on the Matrix-12).

These Zones, an Oberheim innovation, are polyphonic note assignment modules. For each Zone, its control source (one of the sixteen MIDI channels or OMNI) , the range of notes over which it is active (MIDI notes 1 through 127), and the method by which it should assign notes to voices (including Rotate, Reassign, Reset, and three unison modes) may be specified.

The following additional parameters apply only to Matrix-12 Zones: The built in keyboard may be used as a control source, MIDI IN and MIDI OUT may be enabled or disabled separately, and the VOICE ROB feature may been enabled or disabled. When MIDI OUT is enabled, notes played on the keyboard will also go to MIDI OUT on the selected Basic Channel. If the CONTROLLERS option is enabled, the levers, pressure and pedal inputs will also be transmitted to MIDI OUT.

## Master MIDI Page

Accessing the master MIDI page allows further control of the MIDI configuration. These parameters are not programmable. The Xpander's Basic Channel is the MIDI channel which is used when addressing the machine as a whole, i.e. program changes, global controllers and "All Notes Off" commands. The Basic Channel may be set to any one of the sixteen MIDI channels.

### Controller assignment (Lever 1/2, Pedal 1/2)

The controller assignment page is used to define what MIDI data is used when a patch refers to "Lever 1", "Lever 2", "Pedal 1', or "Pedal 2".

The defaults are:

* Lever 1 is assigned to MIDI "Channel Pitch Bend".
* Lever 2 is assigned to MIDI Continuous Controller #1 which is commonly the modulation lever or wheel.
* Pedal 1 is assigned to the Xpander's Pedal 1 jack.
* Pedal 2 is assigned to the Xpander’s Pedal 2 jack.
* Pressure is assigned to MIDI "Channel Pressure".

Any of these may be assigned to any of the MIDI controllers (O - 121). In addition, Lever 2 may be assigned to "Channel Pitch Bend".

There is a fundamental difference between Lever 1/Pedal 1 and Lever 2/ Pedal 2. The difference is that while Lever 1 and Pedal 1 are separate for each channel, Lever 2 and Pedal 2 are only received on the Basic Channel and sent to all voices. An example of this practice is using the default assignments given above, modulate the pitch of each voice with Lever 1, and modulate the amount of vibrato on each voice with Lever 2.

If each voice is receiving notes from a different channel, this will allow independent pitch bends on each voice while Controller #1 data received on the Basic Channel will affect all voices in parallel.

### MIDI Enables

The MIDI Enables page allows selection of which information is transmitted and received via MIDI. The SYSTEMX option controls flow of system exclusive information which includes all page editing and patch transfer.

The XMITCV option (Xpander only), when selected, converts all Control voltage/Gate information received at the back of the Xpander into MIDI Note On/Note Off information. When CV POLY is selected, the CV information is transmitted on the Basic Channel. When CV MONO is selected, the CV information is transmitted on consecutive MIDI channels starting with the Basic Channel.

The ECHO option allows the Xpander to function as a mixer, accumulating commands appearing at its MIDI input (excepting system exclusive commands), combining them with locally generated data (including system exclusive and converted CVs), and re-transmitting them to its MIDI output.

*Measured on an Xpander:* with ECHO on, system exclusive messages come back too: each page select, mode switch and program change is sent back unchanged, and each page edit is answered by `F0 10 02 0A 00 F7`, without content. With ECHO off, nothing comes back. Requests of patches are answered in both cases.

The CONTROL option determines whether "Channel Pitch Bend", "Channel Pressure", and "Channel Controller" information is accepted from MIDI.

The PATCH option enables recognition and transmission of "Channel Patch Change" commands. The MIDI Enables page also allows selection of the scaling of the velocity in Note On and Note Off commands.

The choices are:

* LINEAR - the velocity is not modified before application as a modulation amount.
* EXPO 1 - the velocity is passed through an exponential table where an input of 1 corresponds to an output of 1 and an input of 127 corresponds to an output of 255.
* EXPO 2 - the same as EXPO 1 except the input range for maximum output range is 16 to 120. This is primarily for machines which are capable of sending only a limited range of velocity values.
* EXPO 3 (Matrix-1 2 only) - Similar to the other EXPO modes with linear response in the normal playing range.

The final control on this page is the DEFAULTS option (Xpander Main Processor Software Version 1.1 and earlier only), which when in the NO DEFAULTS mode leaves the MIDI configuration intact when power is cycled. The DEFAULTS ON selection will reset the MIDI configuration at power up (see below).

### Send

The SEND subpage (one of the few not accessible from MIDI) allows the user to send the contents of the current edit buffer to MIDI. There is a separate protocol for requesting patches from and sending patches to an Xpander which is under external control.

### Midi Reset

The MIDI RESET subpage allows the user to reset all MIDI parameters to the default status. That is:

* Basic Channel = 1
* All options on the MIDI Enables page OFF.
* All notes off

The MIDI MUTE key allows the user to clear the gates of all voices as though an All Notes Off command had been received. Alternatively, selecting the TUNE page will both remove the gates of all voices and reset all envelopes.

## Triggers and Gates

Traditionally, triggers have been used to start the attack phase of an envelope. On monophonic synthesizers, a single trigger is generated by playing a key while no other keys are down, and a multi trigger is generated by playing a new key, regardless of whether the voice is already playing. In other words, one single trigger is generated when the gate becomes active, and multi triggers are generated by changing the note while the gate is not changing. The gate is active as long as the key is down.

In the Xpander, the envelopes may be triggered independently from either the single or multi trigger sources as well as from an external signal or any of the LFOS. In addition, the LFOs themselves may be reset to a programmable point in their cycle by the single or multi triggers, an external source, or any of the LFOS.

In general, when a voice is not gated and it receives a Note On command, both a multi and a single trigger are generated and its gate is set active. Successive Note On commands to that voice while it is still gated only generate new multi triggers. When a voice is not gated, successive Note Off commands will also generate multi triggers. However, Zones will not pass Note On commands to already gated voices, but instead turn off an already playing voice and re-gate it.

When the XMITCV option (Xpander only) is selected, a back panel gate which becomes active will generate a MIDI Note On command with a velocity of 40H and the associated CV as the note. If the CV changes while the gate is active, a Note Off for the old CV followed by a Note On with the updated CV will be sent. Internally, however, the CV which changes while the gate is active will generate a multi trigger, but not a single trigger.

# XPANDER MIDI CONTROLLER NOTES

MIDI controllers must be enabled on the Xpander.

1. Select Master Page.

2. Select MIDI.

3. Select Enables.

4. Select (underline) Control.

5. Press page 2 and return to MIDI page.

6. Select CTRLS and check MIDI controller assignments for correct controller routing.

7. Switch to NO DEFAULTS on MIDI ENABLES page if settings are to remain the same on power up.

## Pitch Bend

1. Select VCO 1.

2. Select page 2.

3. Select (underline) Lev 1.

4. Repeat for VCO 2.

## Individualized Vibrato Stored by Patch / Mod Lever

1. Select VCO 1.

2. Select FREQ to modulate.

3. Select LFO X (modulation source).

3. Choose which LFO to use (1 to 5). Enter number in X SELECT.

4. Increase mod amount to hear vibrato.

5. Select LFO page and enter number of the LFO mod source.

6. Reduce LFO AMP amount to 0.

7. Select AMP to modulate.

8. Select LEVER 2 as mod source and adjust amount to full.

9. Adjust LFO mod amount on VCO 1 FREQ for desired depth.

10. Repeat procedure for VCO 2 if desired.

## Single Patch Global Vib (programable enables per patch)

Single patch VIB is a special preassigned multi-patch vib that can add vibrato to all enabled single patches without having to program frequency modulation (vibrato) into each patch separately. For each single patch, VIB is enabled by selecting (underlining) VIB while in page 2 of both VCO 1 and VCO 2 pages. "VIB enable" can be stored in each single patch.

After routing depth amount desired MIDI controller (LEV 2), VIB can be used as a live-performance mod wheel (lever) controller on all enabled single patches.

1. Select VCO 1.

2. Select page 2.

3. Select (underline) VIB.

4. Repeat procedure for VCO 2.

5. Select Master page.

6. Select VIB.

7. Increase AMP amount to audible vibrato depth.

8. Adjust LFO SPEED, and WAVE SHAPE to preference.

9. Reduce AMP amount to 0.

10. Select VIB page 2.

11. Select MIDI controller (LEV 2).

12. Adjust VIB depth amount on Xpander while mod wheel (lever) controller on full.

Note: "VIB enable" should be stored into each patch program that user may use VIB on.

## Programming Sustain Pedal (Non-MIDI)

This procedure is for programming sustain pedal control into a patch when using an Oberheim footswitch directly into an Xpander external Pedal input controller.

1. Plug pedal into "PEDAL 2" for global control.

2. Observe which envelope is modulating VCA 2.(press mod dot). Enter ENV X and number of VCA envelope.

3. Without pressing down on the pedal, increase "RELEASE" amount of the envelope to desired amount of sustain, as if the pedal was depressed.

4. Press "RELEASE" button to modulate and select "PED 2" as source.

5. Reduce the modulation of "PED 2" to a negative amount. Continue reducing, until the sustain level of the sound returns to the desired amount when the foot pedal is not depressed.

## Midi Sustain Controller

MIDI controls must be enabled on the Xpander first, in order for any MIDI controller information to be received. The MIDI Controller number being used (Yamaha sust ped = 64) should be assigned to the appropriate Modulation Source (PED 2) on the MIDI CTRLS page. When using a MIDI controller to operate sustain, the pedal modulation amount (affecting env RELEASE) may operate best with a positive amount.

## Velocity

1. Single patch; select Filter/VCA.

2. Reduce VCA 1 amount to 7.

3. Select VCA 1 to modulate.

4. Select VELOCITY as modulation source.

5. Increase Velocity mod amount to full for reference.

6. Check keyboard response and adjust VEL mod amount.

7. Repeat procedure for filter envelope if desired.

# IMPLEMENTATION NOTES

This section discusses the specifics of the data actually transmitted and received via MIDI. There is also discussion of how ambiguous aspects of the MIDI specification 1.0 were interpreted.

## Status Bytes

Running status is implemented.

## Data bytes

No action is taken on a command until all status and data bytes for that command have been received correctly. This includes patch transfers.

When the ECHO option is on, a received message is not transmitted until all of the corresponding data bytes have been received and the message has been determined valid. When retransmitted, a complete message, including status byte, is always sent.

## All Notes Off

On machines with Main Processor software versions 1.4 and later (both Xpander and Matrix-12), an All Notes Off command received on a given MIDI channel will only turn off notes that were turned on from the same channel. On units with earlier software versions, an All Notes Off command will turn off all notes that were turned on by MIDI commands. Turning a note off involves removing the gate from a voice and starting the release phase of the envelopes.

## Modes

The Xpander does respond to Mode Change messages because the POLY/MONO and OMN I ON/OFF status is programmable with each mufti patch and the Xpander is capable of operating in more than one mode simultaneously. The only response to Mode Change messages is to perform an All Notes Off operation for the specified channel.

There are, however, some similarities between voice configurations and normal MIDI modes. Assigning a voice directly to a MIDI channel (or CV) effectively puts that voice in MONO/OMNI OFF mode. Using a Zone is the same as putting the voices assigned to that Zone into POLY mode. If the Zone input is specified as OMNI, then those voices are in POLY/OMNI ON mode, otherwise they are in POLY/OMNI OFF mode.

Thus a single Xpander multi patch can, for example, be simultaneously run from a CV/Gate input, a single MIDI channel in MONO/OMNI OFF, one Zone in POLY/OMNI ON, and another Zone in POLY/OMNI OFF. This configuration, complete with channel assignments, is programmable with the patch.

## Power On Defaults

(Xpander Main Processor software version 1.1 and earlier only)

If the 'DEFAULTS ON' option is selected, when power is applied the Xpander will reset to Basic channel one- (1), with all voice messages disabled except Note On/Note Off. If the "NO DEFAULTS" option is selected, the state of the MIDI parameters at power-up will be the same as it was before power down.

Note:the DEFAULTS ON/NO DEFAULTS option has been eliminated starting with Xpander Main Processor software version 1.2 ; the Matrix-1 2 will always be in NO DEFAULTS mode.

## Note Off (Status = 1000nnnn / 8xH)

Any voice which is both playing the specified note and listening to the specified channel (directly or through a Zone) will have its gate removed. If any voice is assigned directly to the specified channel, but is not currently gated, reception of a note off event will generate a multi trigger ( but not a single trigger) on the voice, and its pitch will be updated to the value specified in the Note Off event. In addition, that voice's release velocity will be updated.

## Note On (Status = 1001nnnn / 9xH)

Any voice assigned directly to the specified channel will have its pitch and velocity assigned to those specified in the Note On event. A multi trigger will be generated for that voice and, if the voice was not already gated, a single trigger will be generated as well.

If a Zone is listening to the specified channel and the note value is within the limits specified for the Zone, the note and corresponding velocity will be assigned according to the assignment mode to voices in that Zone. A new single and multi trigger will be generated for the affected voices.

If there are no un-gated voices in the Zone, the next voice in the rotation will be "robbed" of its gate and the new note will be played on that voice as though the voice had been free.

## Control Change (Status = 1011nnnn / BxH)

All controllers are received as seven bit values, that is, no distinction is made between MSB and LSB controllers (controllers #0 - 31 and #32 - 63) and values from 1 through 126 are not ignored for switches (controllers 64 - 95). Channel mode messages are only received on the Basic channel and are ignored except that they perform an All Notes Off command.

Control changes which are received for controllers assigned to Pressure, Lever 1, or Pedal 1 are maintained separately for each MIDI channel. Control changes which are received on any channel to which any voice or Zone is assigned will, if the specified controller is assigned to Lever 2 or Pedal 2, update the global Lever 2 or Pedal 2 values respectively.

## Program Change (Status = 1100nnnn / CxH)

Program change messages received on the Basic channel will select that patch number. If the machine is in Multi patch mode, a multi patch will be selected. If in Single mode, a single patch will be selected. If in Patch edit mode, all selected voices will receive that single patch. See [the consequences in multi mode](#selecting-a-multi-patch-or-the-single-patch-of-a-voice).

## Channel Pressure (Status = 1101nnnn / DxH)

The pressure values used in voice modulation are separate for each channel and are only updated by the channel pressure message. This means that when a key is released, a pressure value of zero should be sent, since a Note Off does not automatically clear-the pressure.

## Pitch Wheel Change (Status = 1110nnnn / ExH)

Only eight bits of pitch bend are used. A Pitch Wheel Change message can be assigned to either the Lever 1 or Lever 2 modulation sources (or both). Data sent to lever 1 is kept separate for each channel. If a pitch wheel change message comes in on any channel to which a voice or Zone is assigned and Lever 2 is assigned to BENDER, the Lever 2 value used by all voices will be updated.

The intended use for this difference is to make ft possible to run the voices "monophonically" and have separate pitch bends or to have all voices respond to a pitch bend on any of the channels.

## System Exclusive (Status = F0H)

The Xpander/Matrix-12 uses the system exclusive format extensively to allow exhaustive control from external sources. Patch request and send, page select, edit mode select, and edit value are some of the commands. For more detail on system exclusive formats see Appendix B.

## Tune Request (Status = F6H)

The Xpander does not transmit this message, but will respond to a received Tune Request by selecting the TUNE page and auto-calibrating the VCO frequency and pulse width and the VCF frequency and resonance.

## EOX (Status = F7H)

The Xpander expects incoming system exclusive transmissions to contain a known amount of information. Thus, the command byte will define the amount of information to be received. When that number of data bytes has been received, the transmission is considered to be complete. The machine then waits for the next status byte.

The EOX (End of transmission) message is therefore considered a No-op by the Xpander, although is transmitted as the last byte of every system exclusive message generated. Edit page commands, however, may contain up to six consecutive updates in one transmission. These are processed three bytes at a time.

# APPENDIX A: MIDI IMPLEMENTATION SUMMARY

## Transmitted Data - Channel Voice Messages

### Program select

| Status | Data bytes | Description |
| --- | --- | --- |
| C0H | 0nnn nnnn = 0 through 99**bytes** | Program select (If enabled) |

## Recognized Receive Data - Channel Voice Messages

Note:

1. xxxx: Basic Channel number minus one (i.e., 0000 is Ch. 1, 0001 is Ch.2, etc.).
2. kkkkkkk = Note number.

### Note off

| Status | Data bytes | Description |
| --- | --- | --- |
| 1000 xxxx | 0kkk kkkk<br>0vvv vvvv | Note Off (See notes 1,2)<br>0vvv vvvv = note off velocity |

### Note on

| Status | Data bytes | Description |
| --- | --- | --- |
| 1001 xxxx | 0kkk kkkk<br>0vvv vvvv | Note On (See notes 1,2)<br>0vvv vvvv - 0 Note Off<br>0vv vvvv &gt; 0 note on velocity |

### Control Change

| Status | Data bytes | Description |
| --- | --- | --- |
| 1011 xxxx | 0ccc cccc<br>0nnn nnnn | Control Change (if enabled)<br>0ccc cccc = control number<br>0nnn nnnn = control value |

### Program select

| Status | Data bytes | Description |
| --- | --- | --- |
| 1100 xxxx | 0nnn nnnn | Program Select (If enabled)<br>0nnn nnnn = 0 through 99 |

### Pitch Bend Change

| Status | Data bytes | Description |
| --- | --- | --- |
| 1110 xxxx | 0nnn nnnn<br>0nnn nnnn | Pitch Bend Change LSB<br>Pitch Bend Change MSB |

## Recognized Receive Data - Channel Mode Messages

### All Note off

| Status | Data bytes | Description |
| --- | --- | --- |
| 1011 xxxx | 7BH<br>00H | All Notes Off command.<br>The Xpander turns off all notes that were turned on by MIDI. |

### OMNI off

| Status | Data bytes | Description |
| --- | --- | --- |
| 1011 xxxx | 7CH<br>00H | OMNI mode off<br>The Xpander turns off all notes that were turned on by MIDI. |

### OMNI on

| Status | Data bytes | Description |
| --- | --- | --- |
| 1011 xxxx | 7DH<br>00H | OMNI mode on.<br>The Xpander turns off all notes that were turned on by MIDI. |

### MONO on

| Status | Data bytes | Description |
| --- | --- | --- |
| 1011 xxxx | 7EH<br>00H | MONO mode on<br>The Xpander turns off all notes that were turned on by MIDI. |

### POLY on

| Status | Data bytes | Description |
| --- | --- | --- |
| 1011 xxxx | 7FH<br>00H | POLY mode on<br>The Xpander turns off all notes that were turned on by MIDI. |

## Recognized Receive Data - System messages

| Status | Data bytes | Description |
| --- | --- | --- |
| F6H |  | Tune Request (tune all) |

# APPENDIX B: SYSTEM EXCLUSIVE INFORMATION

Note: The Xpander and Matrix-12 both use System Exclusive Device Number 02H except during Multi Patch data dumps when the Matrix-12 uses 04H.

## Transmitted Data - Channel Voice Messages

### Program data dump follows

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**01H**<br>0ccc cccc<br>0ppp pppp<br>&lt;data&gt; | System exclusive. Oberheim I.D. number.<br>Xpander = 02H (See note 3)<br>Matrix-12 = 04H (Multi patch dump only)<br>Command byte 1 Program data dump follows.<br>Command byte 2: Program type<br>0ccc cccc = 0 :voice data<br>0ccc cccc = 1: multi patch data<br>Command byte 3: Program number<br>Program data. See [bulk data format](#bulk-data-format-cc-programming-language) for details.<br>End of System Exclusive status byte (EOX) |

### Copy

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>02H<br>**04H**<br>0xxx xxxx<br>0000 000x | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 2<br>Command byte 1 : Copy<br>Data : Lower 7 bits first followed by<br>most significant bit.<br>End of System Exclusive status byte (EOX) |

### Store

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>02H<br>**07H**<br>0xxx xxxx | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 2<br>Command byte 1 : Store<br>Data: program number.<br>End of System Exclusive status byte (EOX) |

### Page edit follows

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>02H<br>**0AH**<br>00H<br>&lt;data&gt; | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 2<br>Command byte 1 : Page edit follows<br>See “recognized receive data”, same command.<br>End of System Exclusive status byte (EOX) |

### Page and subpage select

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>02H<br>**0BH**<br>0ppp pppp<br>0ppp pppp | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 2<br>Command byte 1 : Page and subpage select<br>Page number<br>Subpage number<br>End of System Exclusive status byte (EOX) |

### Programmer mode switches

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>02H<br>**0DH**<br>0xxx xxxx<br>0000 000x | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 2<br>Command byte 1 : Programmer Mode Switches<br>Data : Lower 7 bits first followed by<br>most significant bit.<br>End of System Exclusive status byte (EOX) |

### Up/Down

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>02H<br>**0EH**<br>04H or 08H | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 2<br>Command byte 1 : Up/Down<br>Data: 04H = “+” key, 08H = “-” key<br>End of System Exclusive status byte (EOX) |

### Modulation Edit follows

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>02H<br>**0FH**<br>&lt;data&gt; | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 2<br>Command byte 1 : Modulation Edit follows<br>Data. See “recognized receive data”, same command.<br>End of System Exclusive status byte (EOX) |

## Recognized Receive Data

### Program data dump request

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**00H**<br>0ccc cccc<br>0ppp pppp | System exclusive. Oberheim I.D. number<br>Device number - Xpander = 02H (See note 3)<br>Command byte 1 : Program data dump request<br>Command byte 2: Program type<br>0ccc cccc = 0 voice data<br>0ccc cccc &gt; 0 multi patch data<br>Command byte 3: Program number<br>End of System Exclusive status byte (EOX ) |

On receipt of this message, an Xpander or Matrix-12 will respond by transmitting a Program Data Dump Follows message for the requested patch. This does not affect the contents of the edit buffer.

### Program data dump follows

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**01H**<br>0ccc cccc<br>0ppp pppp<br>&lt;data&gt; | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H (See note 3)<br>Matrix-12 = 04H (Multi patch dump only)<br>Command byte 1 Program data dump follows.<br>Command byte 2: Program type<br>0ccc cccc = 0 voice data ,<br>0ccc cccc = 1 multi patch data<br>Command byte 3: Program number (0 to 99)<br>Program data. See [bulk data format](#bulk-data-format-cc-programming-language) for details.<br>End of System Exclusive status byte (EOX) |

On receipt of this message the data is stored into patch memory at the specified location. This does not affect the contents of the edit buffer.

### All data dump request

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**02H**<br>00H | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1 : All data dump request<br>Command byte 2: voice data<br>End of System Exclusive status byte (EOX) |

### All data dump request (Matrix-12)

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**02H**<br>01H | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1: All data dump request<br>Command byte 2 Multi patch data (Matrix-12)<br>End of System Exclusive status byte (EOX |

Receipt of this message causes the entire contents of the Xpander or Matrix-12 to be dumped in a series of Program Data Dump Follows messages. The single patches are dumped first, then the multi patches. Each patch is sent as a separate complete SysEx message bracketed by F0H-F7H. The contents of the edit buffer are not affected.

*Measured on an Xpander:* the request `F0 10 02 02 00 F7` gives 200 messages, 52200 bytes: 100 single patches of 399 bytes, then 100 multi patches of 123 bytes. In the backup examined, each group goes from 99 down to 0. Earlier versions of this document gave an ascending order: read the program number of each message, do not count them.

### Copy

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0dd dddd<br>**04H**<br>0xxx xxxx<br>0000 000x | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1 : Copy<br>Data : Lower 7 bits first followed by most significant bit. :&lt;id_lo&gt;: See Definitions for Programmer Mode (0DH),<br>:&lt;id_hi&gt;: but low order 2 bits of id_lo must be 0.<br>End of System Exclusive status byte (EOX) |

This message may only be used in multi patch mode when a single voice is currently selected. The effect is to copy the contents of that voice's edit buffer to the edit buffers of the specified voices. Note that this can not be used to copy an edit buffer from one bank to the other on a Matrix-12.

### Display control command

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>0ccc cccc<br>&lt;data&gt; | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1 : Display control command<br>**05H** = Xpander<br>**06H** = Matrix-12<br>00H = display control off<br>01H : &lt;disposition&gt;: 80 bytes of ASCII data follows<br>02H = display on<br>ASCII data<br>End of System Exclusive status byte (EOX) |

This message will cas the receiving unit to display up to 80 characters of ASCII in the center two displays. All characters must be in the range 20H-5FH (space to underscore). The data is written into a separate buffer which is then displayed. Each message rewrites the buffer starting at the first character so that if fewer than 80 characters are written, data from a previous message may appear in the display. If no text is sent before the EOX in a `<disposition>`=1 message, the entire previous contents of the message buffer will be displayed.

### Store

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**07H**<br>0xxx xxxx | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1 : Store<br>Data: Program number (0 to 99)<br>End of System Exclusive status byte (EOX) |

Store the current edit buffer (single or multi) into the specified patch location.

In single patch mode this will always store the current edit buffer into a single patch location.

In multi mode, the effect depends on what is actively selected: If a multi patch is selected, then the multi patch edit buffer will be stored. But if a single voice within a multi-patch is selected, that voice's edit buffer will be stored as a single patch. *Measured on an Xpander*, see [Storing](#storing).

### Page edit follows

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**0AH**<br>00H<br>&lt;data&gt; | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte .1 : Page edit follows<br>[&lt;id&gt; 00 &lt;rot_lo&gt; &lt;rot_hi&gt; &lt;val_lo&gt; &lt;val_hi&gt;]<br>&lt;id&gt;:<br>= 00H - 05H for actions on with top buttons.<br>= 08H - 0DH for actions on with bottom buttons.<br>= 18H - 1DH for actions on rotary encoders.<br>&lt;rot&gt; (8 bit value in two bytes, MS bit in d0 of second byte) : amount that a rotary switch has been turned as an 8 bit, 2's complement number.<br>&lt;val&gt; (same as &lt;rot&gt;): value for controller as 8 bit 2Us complement number. Note that flags (e.g. VCO2 Sync) have a value of 0 or 1.<br>End of System Exclusive status byte (EOX) |

In the special case when a modulation is cleared from the modulation routings page on the Matrix-12, `<id>` is 0AH, and `<val>` is 3FH.

### Page and Subpage select

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**0BH**<br>0ppp pppp<br>0ppp pppp | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1 : Page and Subpage select<br>Page number<br>Subpage number<br>End of System Exclusive status byte (EOX) |

This message selects the specified page and sub page. If this page is not defined in the current mode, the command will be ignored.

### Transpose

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**0CH**<br>&lt;xpose_lo&gt;<br>&lt;xpose_hi&gt; | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1 : Programmer mode switches<br>These bytes represent a 8 bit, 2Us complement<br>number in the range of -24 to +24 (?)<br>End of System Exclusive status byte (EOX) |

This sets the Master Transpose of the unit.

### Programmer mode switches

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**0DH**<br>&lt;id_lo&gt;<br>&lt;id_hi&gt; | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1 : Programmer mode switches<br>&lt;id&gt; (8 bit quantity in two bytes) as follows:<br>SINGLE 01H (01H 00H)<br>MULTI 02H (02H 00H)<br>1/7 04H (04H 00H)<br>2/8 08H (08H 00H)<br>3/9 10H (10H 00H)<br>4/10 20H (20H 00H)<br>5/11 40H (40H 00H)<br>6/12 80H (00H 01H)<br>End of System Exclusive status byte (EOX) |

Note that pressing several (Patch Edit) buttons simultaneously produces an `<id>` that is the inclusive OR of the appropriate bits.

(Note: if you wish, that changing from SINGLE to MULTI mode or vice-versa generates a report of the pedal and lever controller values. Power-On generates reports of the pedal positions only. Invoking the "OBERHEIM" patch via STORE-CLEAR generates controller values and a jump to the VCO1 page.)

### Up/Down

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**0EH**<br>04H or 08H | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1 : Up/Down<br>Data: 04H = “+” key, 08H = “-” key<br>End of System Exclusive status byte (EOX) |

Note: this data byte was previously documented as a bit field ("Set bit 3 = '+' key, Set bit 2 = '-' key"), which does not match the values actually observed on the wire. It has been corrected to the two discrete values above (04H for "+", 08H for "-"), verified against the [Xplorer](https://github.com/xplorer2716/XplorerEditor) reference implementation, which treats them as exact byte matches rather than a bit field.

Changing program numbers with the “+” and “-“ keys generates the system exclusive message above. It does not generate a normal MIDI patch change message. Changing program numbers by typing the two digits generates a MIDI program change message, but not the system exclusive message.

The messages generated are identical in SINGLE, MULTI, and Reselecting single voices within a MULTI patch mode.

### Modulation edit follows

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**0FH**<br>00H<br>&lt;data&gt; | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1 : Modulation edit follows<br>[&lt;id&gt; 00 &lt;action&gt; &lt;val_lo&gt; &lt;val_hi&gt;]<br>&lt;id&gt;:0-5, where 0 is the first modulation for the page, 1 is the second, etc.<br>&lt;action&gt;: specifies val (8 bits in 2 bytes):<br>00 Add Modulation Source: ID of source range 0-26<br>01 Delete Modulation N/A<br>02 Change Source New source ID range 0-26<br>03 Set value Value (unsigned)<br>04 Dial Value Amount of change<br>05 Set Quantize 0 = off, 1 = quantize<br>06 Toggle Quantize N/A<br>07 “+” or “-“ : 0 = “+”, 1 = “-“<br>End of System Exclusive status byte (EOX) |

### Card select (Matrix-12 only)

| Status | Data bytes | Description |
| --- | --- | --- |
| F0H<br>F7H | 10H<br>0ddd dddd<br>**10H**<br>0nnn nnnn | System exclusive. Oberheim I.D. number<br>Device number: Xpander = 02H<br>Command byte 1 : Card select (Matrix-12 only)<br>Voice Card number:<br>0 to select voices 1-6<br>1 to select voices 7 - 12<br>End of System Exclusive status byte (EOX) |

# PAGE NUMBER DEFINITION

| Page # (dec) | Page # (hex) | Page description |
| --- | --- | --- |
| 0 | 0H | Master x |
| 1 | 1H | Tune x |
| 2 | 2H | Chain |
| 3 | 3H | Master Misc (M12) |
| 3 | 3H | Gate (Xp) x |
| 4 | 4H | Voice On/Off |
| 5 | 5H | MIDI |
| 6 | 6H | Cassette |
| 7 | 7H | Send Cassette |
| 8 | 8H | Check Cassette |
| 9 | 9H | From Cassette |
| 15 | FH | Load All |
| 16 | 10H | Load One |
| 17 | 11H | Load Single |
| 18 | 12H | Load Multi |
| 19 | 13H | Load Chain |
| 20 | 14H | Start Load |
| 21 | 15H | Load Global |
| 22 | 16H | MIDI Basic Channel |
| 23 | 17H | MIDI Controllers |
| 24 | 18H | MIDI Enables |
| 25 | 19H | MIDI Send Patch |
| 26 | 1AH | MIDI Reset |
| 27 | 1BH | MIDI Mute |
| 29 | 1DH | Version x |
| 32 | 20H | VCO 1 x |
| 33 | 21H | VCO 2 x |
| 34 | 22H | VCF / VCA x |
| 35 | 23H | FM / Lag x |
| 40 | 28H | Env 1 x |
| 41 | 29H | Env 2 x |
| 42 | 2AH | Env 3 x |
| 43 | 2BH | Env 4 x |
| 44 | 2CH | Env 5 x |
| 48 | 30H | LFO 1 x |
| 49 | 31H | LFO 2 x |
| 50 | 32H | LFO 3 x |
| 51 | 33H | LFO 4 x |
| 52 | 34H | LFO 5 x |
| 56 | 38H | Track 1 |
| 57 | 39H | Track 2 |
| 58 | 3AH | Track 3 |
| 64 | 40H | Ramp 1 x |
| 65 | 41H | Ramp 2 x |
| 66 | 42H | Ramp 3 x |
| 67 | 43H | Ramp 4 x |
| 80 | 50H | Zone 1(M12) x |
| 81 | 51H | Zone 2(M12) x |
| 82 | 52H | Zone 3(M12) x |
| 83 | 53H | Zone 4(M12) x |
| 84 | 54H | Zone 5(M12) x |
| 88 | 58H | Misc Name(M12) |
| 89 | 59H | Name(Xp) |
| 96 | 60H | Transpose |
| 97 | 61H | Pan |
| 98 | 62H | VASSIGN / CVMIDI |
| 99 | 63H | Zone (Xp) |
| 100 | 64H | Zone Input(Xp) |
| 101 | 65H | Zone Limits(Xp) |
| 102 | 66H | Zone Mode(Xp) |
| 103 | 67H | Volume |
| 104 | 68H | VIB |
| 105 | 69H | Name(M12), Misc (Xp) |
| 106 | 6AH | Detune (M12) |
| 107 | 6BH | Mod Routings |

- Page 105 was given for the Matrix-12 only. *Measured:* the Xpander sends it when MISC is pressed in multi mode, then page 89 for the name.
- Page 106: the multi patch of the Xpander holds no detune (*measured*); the owner's manual of the Matrix-12 describes one (*documented*).
- The original list has no page for the sixth Zone of the Matrix-12.

# MULTI MODE: MESSAGES AND DELAYS

Measured on one Xpander, except where said. Messages are in hexadecimal; the two-byte values are described in [Page edit follows](#page-edit-follows-1).

## Selecting a multi patch or the single patch of a voice

A program change has two meanings in multi mode, given by the last [programmer mode switch](#programmer-mode-switches-1):

| Messages | Effect |
| --- | --- |
| `F0 10 02 0D 02 00 F7` (MULTI), then `Cn pp` | selects multi patch pp |
| `F0 10 02 0D 04 00 F7` (PATCH EDIT 1), then `Cn pp` | gives single patch pp to voice 1 of the current multi patch |

The PATCH EDIT switches of voices 1 to 6 are `04 00`, `08 00`, `10 00`, `20 00`, `40 00` and `00 01`. A program that follows the panel must thus remember the last 0DH message.

Send MULTI again after the voices, before any other edit or a store.

Pressing MULTI while an edited multi patch is already selected starts a comparison with the stored patch; the Xpander then refuses to store and to change patch until MULTI is pressed again (*documented*, owner's manual of the Xpander; not tried by MIDI).

Edits that are not stored survive a change to SINGLE and back to MULTI. They are lost when the same patch number is selected again.

## Storing

`F0 10 02 07 pp F7` also has two meanings:

- after MULTI, it stores the multi patch in multi patch pp;
- **with a voice selected, it stores the sound of this voice in single patch pp**, which is overwritten, and this voice then uses single patch pp.

## Editing

Select the page (0BH), then send page edits (0AH). Each of these three forms is accepted for the controls below, except the lag of the vibrato and the name, described after the table:

| Message | Meaning |
| --- | --- |
| `F0 10 02 0A 00 <18+c> 00 <rot> 00 00 F7` | knob c turned by rot |
| `F0 10 02 0A 00 <08+c> 00 00 00 <val> F7` | value itself, by the lower button c |
| `F0 10 02 0A 00 <18+c> 00 00 00 <val> F7` | value itself, by the knob c |

The panel only sends the **movement** of a knob, with a value of 0: to follow it, a program must know the value before. Sending the value itself does not need it. `<val>` and `<rot>` are signed. A value too low or too high is brought back to the limit (tried on the transpose).

| Page | Subpage | Controls c (0 to 5, from the left) |
| --- | --- | --- |
| 96 Transpose, 97 Pan, 98 CV/MIDI, 103 Volume | 0 | 0 to 5: voices 1 to 6 |
| 104 VIB | 0 | 0 speed, 1 wave, 5 amplitude |
| 104 VIB | 1 | 1 source for the speed, 2 its amount, 4 source for the amplitude, 5 its amount; lag: upper button 00 |
| 100 Zone input | 0 | 0, 2, 4: zones 1 to 3 |
| 101 Zone limits | 0 | 0 and 1, 2 and 3, 4 and 5: low and high limits of zones 1 to 3 |
| 102 Zone mode | 0 | 0, 2, 4: zones 1 to 3 |
| 89 Name | 0 | 0 cursor, 2 character |

- Page 99 (ZONE) is the entry of pages 100 to 102.
- Lag of the vibrato: `F0 10 02 0A 00 00 00 00 00 <val> F7`, 0 or 1, both accepted.
- The character of the name is changed where the cursor was left. Moving the cursor from outside was not tried. A dump of the whole patch is surer.
- A zone limit that reaches the other one takes it along: with limits 30 and 60, a low limit of 70 gives 70 and 70.
- The transpose goes from -36 to +24. The owner's manual of the Xpander says two octaves each way.

## Dumps and requests

- A request (`F0 10 02 00 01 pp F7`) gives the **stored** multi patch, never the edits in progress.
- A multi patch dump sent to the Xpander is stored at once, without a store command.

## Delays

Time between two messages, tried with two computers, one of them a virtual machine:

| Case | Right | Wrong |
| --- | --- | --- |
| After a change of mode (SINGLE, MULTI) followed by a program change, an edit or a store | 250 ms (30 tries of 30, on the virtual machine only) | 100 ms: edits or stores lost, on both computers |
| PATCH EDIT, program change, MULTI, for each voice in turn | 100 ms (6 of 6) | 50 ms: 5 tries of 6; the program change was taken as a multi patch |
| Edits, each after the select of its page | 50 ms and 100 ms (100 edits each, on both computers) | 30 ms: 16 wrong values among the 44 edited |

Too short a delay does not only lose edits. During the 100 edits at 30 ms, a **stored** single patch that no message named changed by one value, in each of the two runs. The cause is not known. Keep a backup of the memory while testing.

## Differences of the Matrix-12

Nothing here was checked on a Matrix-12.

| Subject | Xpander (measured) | Matrix-12 (documented) |
| --- | --- | --- |
| Device number of a multi patch dump | 02H | 04H; 02H in every other message |
| Voices | 6 | 12, in two banks chosen by the Card select message (10H) |
| Zones | 3, pages 99 to 102 | 6, pages 80 to 84 listed for the first five |
| Source of a voice | Zones 1 to 3, CV 1 to 6, MIDI channels 1 to 16 | Zones 1 to 6, MIDI channels 1 to 16 |
| Eighth position of the pan | DIR, the output of the voice | OFF; the output of the voice with an optional kit |
| Detune of each voice | none | -31 to +31, a quarter tone each way |
| Transpose | -36 to +24 | -36 to +24 |
| Options of a zone | none | MIDI in, MIDI out, voice rob, keyboard, controllers |
| Request of all the patches | 02H 00H | 02H 01H |

# BULK DATA FORMAT (C/C++ programming language)

Because MIDI requires that the most significant bit of bytes transmitted within a system exclusive message be 0, 8 bit quantities must be transmitted in two bytes. In fact, with the Xpander, all data are transmitted as a pair of bytes, even though most only require the first byte, and the second byte is thus generally zero. There are only a few cases where both bytes are used.

Unused bits are sometimes set in uploads, so it is wise to mask out the unused bits before interpreting the bits from an upload.

Different ways are used to represent negative numbers depending on the parameters. See the implementation hereafter for details.

In the tables below, "value" means such a pair of bytes: `(first & 7FH) | ((second & 01H) << 7)`. Values are numbered from 0, after the six bytes of the header.

## Single patch

`F0 10 02 01 00 <program> <392 bytes> F7`: 399 bytes, 196 values. The dump is the same for the Xpander and the Matrix-12 (*documented*): it does not tell which one sent it.

| Values | Content |
| --- | --- |
| 0-11 | VCO 1, VCO 2: frequency, detune (signed 8 bits), pulse width, volume, fixed modulations (bit 0 KEYBD, 1 LAG, 2 LEV1, 3 VIB), waves (bit 0 TRI, 1 SAW, 2 PULSE, 3 SYNC, 4 NOISE) |
| 12-17 | VCF: frequency, resonance, mode (0 to 14), VCA 1, VCA 2, fixed modulations |
| 18-22 | FM amplitude, FM destination (0 VCO1, 1 VCF), lag input, lag rate, lag mode (bit 0 LEGATO, 1 EXPO, 2 EQUAL TIME) |
| 23-57 | LFO 1 to 5: speed, retrigger mode, lag, wave, retrigger point, sampled source, amplitude |
| 58-97 | ENV 1 to 5: flags, LFO trigger, delay, attack, decay, sustain, release, amplitude |
| 98-115 | TRACK 1 to 3: input, points 1 to 5 |
| 116-127 | RAMP 1 to 4: rate, flags, LFO trigger |
| 128-187 | 20 modulations: source, amount (bits 0-5), sign (bit 6) and quantize (bit 7), destination. An entry whose source is above 26 or destination above 46 is not used |
| 188-195 | Name, 8 ASCII characters |

The names of the codes are in `XpanderSysEx.h`.

## Multi patch of the Xpander

`F0 10 02 01 01 <program> <116 bytes> F7`: 123 bytes, 58 values. *Measured*: two multi patches were set by hand on the panel, then read in the dump. For the lists, several choices were read and the order of the others was seen on the screen.

| Values | Content | Possible values |
| --- | --- | --- |
| 0-5 | Transpose, voices 1 to 6 | -36 to +24 semitones, signed 8 bits |
| 6-11 | Volume, voices 1 to 6 | 0 to 63 |
| 12-17 | Pan, voices 1 to 6 | 0 LEFT, 1 LF2, 2 LF1, 3 MID, 4 RT1, 5 RT2, 6 RIGHT, 7 DIR (output of the voice) |
| 18 | Vibrato speed | 0 to 63 |
| 19 | Vibrato lag | 0 off, 1 on |
| 20 | Vibrato wave | 0 TRIANGLE, 1 UP SAW, 2 DOWN SAW, 3 SQUARE, 4 RANDOM, 5 NOISE |
| 21 | Vibrato amplitude | 0 to 63 |
| 22, 23 | Source moving the speed, the amplitude | 0 OFF, 1 LEV2, 2 PED2 |
| 24, 25 | Amount for the speed, for the amplitude | 0 to 63 |
| 26-31 | CV/MIDI: source of voices 1 to 6 | 0-2 Zones 1 to 3, 3-8 CV 1 to 6, 9-24 MIDI channels 1 to 16 |
| 32-34 | Input of zones 1 to 3 | 0-15 MIDI channels 1 to 16, 16 OMNI |
| 35-40 | Limits: low then high, zone after zone | 0 to 127 |
| 41-43 | Mode of zones 1 to 3 | 0 ROTATE, 1 REASSIGN, 2 RESET, 3 UNI-LOW, 4 UNI-HIGH, 5 UNI-LAST |
| 44-49 | Single patch of voices 1 to 6 | 0 to 99 |
| 50-57 | Name, 8 characters | ASCII 32 to 95 |

The structure given until version 1.2 of `XpanderSysEx.h`, as an untested comment, was wrong: it had a detune for each voice, which the Xpander does not send, and it had neither the single patches nor the name.

A multi patch that was never programmed may hold any value, out of these ranges too: in the memory examined, all 100 multi patches did, with single patch 127 or limits in the wrong order. Check every value before using it as an index.

## Multi patch of the Matrix-12

**Assumed, never checked on an instrument.** Only the device number is *documented*: `F0 10 04 01 01 <program> <data> F7`. The size, 243 bytes or 118 values, is the one of the file described below, and may be wrong. Values 0 to 97 come from an untested structure of the original comments. That structure had no single patches; their place, and the place of the name, were read in a single `.syx` file of unknown origin, which holds other messages besides the patches. The values of its 100 multi patches all stay within the ranges of this table, but no setting was changed on a Matrix-12 to confirm the meaning of a value.

| Values | Content |
| --- | --- |
| 0-29 | Voices 1 to 6: transpose, volume, pan, detune, source, 6 values each |
| 30-59 | Voices 7 to 12: the same |
| 60-67 | Vibrato, in the order of the Xpander |
| 68-97 | Zones 1 to 6: input, low limit, high limit, mode, options |
| 98-109 | Single patch of voices 1 to 12 |
| 110-117 | Name, 8 characters |

The source would be 0-5 for Zones 1 to 6 and 6-21 for MIDI channels 1 to 16. The order of the bits of the zone options is not known.

### Help wanted: a dump of a Matrix-12

If you own a Matrix-12, a dump of all its patches, with what its screen shows for one multi patch, would settle the question. Nothing is written in the synthesizer. The steps are *documented* in its owner's manual (first edition, P/N 950039, pages 65 and 66); they were not tried here.

1. Connect the MIDI OUT of the Matrix-12 to the MIDI IN of the computer. On the computer, open a program that records system exclusive messages, such as MIDI-OX (Windows) or SysEx Librarian (macOS).
2. Turn on system exclusive: press MASTER PAGE, then select MIDI, ENABLES and SYSTEMX. SYSTEMX must be underlined.
3. Open the page that sends the patches: press MASTER PAGE, then select MIDI and SEND.
4. Turn knob 4 fully counter-clockwise, until the destination patch is ALL. The upper display reads SEND ALL PATCHES TO MIDI.
5. **Only now**, start the recording on the computer. With system exclusive on, each button and each knob also sends a message, which would be mixed with the patches.
6. Press START. The display reads SENDING, for about 20 seconds. Do not touch the synthesizer.
7. When the display is back to the list of the MIDI pages, stop the recording, and save it as a `.syx` file. The single patches alone make 39900 bytes: a smaller file is not complete.
8. Choose one multi patch whose voices have different settings. Write down its number and its name, then what the screen shows: for each voice, the single patch, transpose, detune, volume, pan and source (VASSIGN); for each zone, the input, limits, mode and options; and the vibrato. Photos of the screen are fine.

Then open an [issue](https://github.com/xplorer2716/OberheimXpanderMidiSpec/issues) with the `.syx` file, in a `.zip`, and these notes. Please say if the file comes directly from the synthesizer, and give its software version if you know it.

## Source code

The folder `src/XpanderPatchViewer` holds commented example code, in portable C++17 without any dependency, published under the GNU General Public License V3. It was kept simple, and its comments explain the protocol with examples in bytes, so that it can be translated into another language. To implement the protocol, only the two `XpanderSysEx` files matter.

| File | Content |
| --- | --- |
| `XpanderSysEx.h`, `XpanderSysEx.cpp` | what a patch holds, then the decoding of the dumps. Start here |
| `PatchAnalysis.h`, `PatchAnalysis.cpp` | what a multi patch means: who plays what, splits, layers, single patches used |
| `PatchPrinter.h`, `PatchPrinter.cpp` | display |
| `HtmlExport.h`, `HtmlExport.cpp` | the decoded patches as JSON, put in the web page. Written for speed, not as an example |
| `report` | the web page: all its look, diagrams and charts, in HTML, CSS and JavaScript |
| `XpanderPatchViewer.cpp` | command line |
| `tests` | tests of the decoding, with the two multi patches set by hand on an Xpander |

Build it with the solution `XpanderPatchViewer.sln` (Visual Studio 2022), or with CMake, which also builds the tests. From the folder of `CMakeLists.txt`:

```text
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

On Windows, `build.bat` does the first two steps. Only the CMake build makes `report.html`, the page that the option `--html` needs next to the program. It downloads the libraries of the page once; without network, the rest is built all the same.

## Demo application: XpanderPatchViewer

This command line utility shows the content of a raw SysEx file: single patches, multi patches of an Xpander or a Matrix-12, in any number and order. Other messages are skipped and counted, truncated or damaged ones are reported.

```text
XpanderPatchViewer FILE [options]
```

`FILE` is the `.syx` file to read, one at a time. It is never modified. The options can come before or after it.

| Option | Effect |
| --- | --- |
| none | every patch in full if the file holds 7 patches or less, else the same as `--list` |
| `--list` | the name of each single patch, one line for each valid multi patch, then the synthesis |
| `--summary` | the synthesis only: what the file holds, which single patches are used, what was skipped or damaged |
| `--all` | every patch in full, then the synthesis |
| `--single N` | single patch `N` in full, 0 to 99. Can be given several times |
| `--multi N` | multi patch `N` in full, then each single patch it uses. Can be given several times, and with `--single` |
| `--no-singles` | with `--multi`: without the single patches it uses |
| `--html` | makes a web page instead of the text (see below) |
| `--clean` | saves a copy of the file with its single and multi patches only (see below) |
| `--no-color` | no colours. They are also off if the variable `NO_COLOR` is set, or if the output goes to a file |
| `--help` | the list of the options |

If several options ask for different displays, only the first of this order counts: `--help`, `--clean`, `--html`, `--single` and `--multi`, `--all`, `--list`, `--summary`.

```text
XpanderPatchViewer backup.syx                     the list and the synthesis
XpanderPatchViewer backup.syx --single 47         single patch 47
XpanderPatchViewer backup.syx --multi 1 --multi 2 --no-singles
XpanderPatchViewer backup.syx --all > backup.txt  everything, in a text file
XpanderPatchViewer backup.syx --html              the web page backup.html
XpanderPatchViewer backup.syx --clean             the patches only, in backup-clean.syx
```

The program returns 0, or 1 if an option is wrong, if the file cannot be read, if a patch asked for is not in it, if no patch could be decoded (except with `--html`), or if the web page or the clean file cannot be written.

Without option, a file of a few patches is shown in full, a larger one as a list and a synthesis. The MIDI 1.0 specification calls note 60 the middle C and gives no octave number: the viewer shows the number, and names it C4, as in scientific pitch notation. Other programs, Xplorer among them, name it C3.

A multi patch of a Matrix-12 is recognised by its device number and decoded with the assumed layout, under a warning. If its size is another one, its values are shown without decoding.

`--clean` writes the new file in the folder of `FILE`, with `-clean` added to its name. A file that is already there is never replaced: the program stops with an error. The new file holds the program data dumps (command 01H) of the single and multi patches, unchanged and in the same order, and nothing else: the other messages, such as the page selects (0BH) and page edits (0AH) recorded while the panel was used, and the bytes outside of any message are removed. If only the final F7H of a patch is missing, it is added. A patch that is truncated, or whose size is not the known one, is left out with a warning.

`--html` writes the page in the folder of `FILE`, with the same name and the extension `.html`. A page that is already there is replaced. On Windows, the page is then opened in the browser, unless the output of the program goes to a file. The program needs `report.html` in its own folder (see [Source code](#source-code)).

The page is a single file that works without network. It starts with a dark theme; a button changes it. It has:

- an overview: the whole memory, which single patches the multi patches use, what modulates what, the filters;
- for each single patch: a diagram of its signal and modulations, its envelopes, LFOs, tracking generators and ramps, and the patches with the closest settings. A modulator that is not used is pale;
- for each multi patch: a diagram from the notes to the single patches, its zones on a keyboard, its voices;
- a map in 3D where patches with close settings are close, with the list of those that are the same, and an atlas of the envelopes.

The page includes [Apache ECharts](https://echarts.apache.org) (Apache-2.0), [elkjs](https://github.com/kieler/elkjs) (EPL-2.0) and [three.js](https://threejs.org) (MIT).

Output for one of the two multi patches set by hand:

```text
== MULTI 01 "ABCDEFGH" for Xpander =================================================================
  VOICE  SINGLE PATCH          PLAYED BY    TRANSPOSE  VOLUME  PAN
    1    01 (not in this file) Zone 1              +1      11  LEFT
    2    22 (not in this file) Zone 3              +2      12  LF2
    3    23 (not in this file) CV 1                +3      13  LF1
    4    24 (not in this file) CV 6                -1      14  MID
    5    25 (not in this file) MIDI ch 1           -2      15  RT1
    6    26 (not in this file) MIDI ch 16          -3      16  RT2
  ZONE   INPUT        LOW NOTE    HIGH NOTE   MODE       VOICES
    1    MIDI ch 1    30 (F#1)    40 (E2)     ROTATE     1
    2    MIDI ch 5    50 (D3)     60 (C4)     ROTATE     none
    3    OMNI         70 (A#4)    80 (G#5)    ROTATE     2
  VIBRATO         SQUARE, speed 41 (moved by LEV2, amount 20), amplitude 42 (moved by PED2, amount
                  30), lag on
  IN SHORT
    Zone 1        voice 1, MIDI channel 1, notes 30 (F#1) to 40 (E2), ROTATE
    Zone 3        voice 2, any MIDI channel, notes 70 (A#4) to 80 (G#5), ROTATE
    CV 1          voice 3, played by the CV input
    CV 6          voice 4, played by the CV input
    MIDI ch 1     voice 5, MIDI channel 1, all notes
    MIDI ch 16    voice 6, MIDI channel 16, all notes
    Split         Zone 1 + Zone 3: each its own notes
    Layer         Zone 1 + MIDI ch 1: play together on notes 30 (F#1) to 40 (E2)
    Layer         Zone 3 + MIDI ch 1: play together on notes 70 (A#4) to 80 (G#5)
    Layer         Zone 3 + MIDI ch 16: play together on notes 70 (A#4) to 80 (G#5)

== SYNTHESIS =======================================================================================
  File            123 bytes, system exclusive messages: 1
  Synthesizer     Xpander, told by the multi patches
  Multi patches   1: 1 for Xpander, 0 for Matrix-12
                  valid: M01
  Singles missing 6 used but not in this file: S01 S22-S26
  Skipped         other Oberheim messages: 0, other makers: 0, bytes outside of any message: 0
```

Output for a single patch:

```text
== SINGLE 99 "OBERHEIM" (Xpander or Matrix-12) =====================================================
  VCO      FREQ  DETUNE    PW   VOL   WAVES                     FREQ FOLLOWS
   1         12       0    31    63   SAW                       KEYBD LEV1 VIB
   2         12       0    31    63   SAW                       KEYBD LEV1 VIB
  VCF      FREQ     RES  VCA1  VCA2   MODE                      FREQ FOLLOWS
             48       0    63     0   4 POLE LOW                KEYBD LEV1
  FM              amplitude 0, to VCO1
  LAG             input KBD, rate 10, LINEAR
  LFO     SPEED     AMP   WAVE              LAG   RETRIGGER
   1         56      63   TRIANGLE          off   OFF
   2         56      63   TRIANGLE          off   OFF
   3         56      63   TRIANGLE          off   OFF
   4         56      63   TRIANGLE          off   OFF
   5         56      63   TRIANGLE          off   OFF
  ENV  DELAY ATTACK  DECAY SUSTAIN RELEASE   AMP   MODE
   1      0      0      0      63       0    63   SINGLE
   2      0      0      0      63       0    63   SINGLE
   3      0      0      0      63       0    63   SINGLE
   4      0      0      0      63       0    63   SINGLE
   5      0      0      0      63       0    63   SINGLE
  TRACK   INPUT   POINTS 1 TO 5
   1        KBD     0  15  31  47  63
   2        KBD     0  15  31  47  63
   3        KBD     0  15  31  47  63
  RAMP     RATE   MODE
   1         31   SINGLE
   2         31   SINGLE
   3         31   SINGLE
   4         31   SINGLE
  MODULATIONS: 2 of 20 (source > destination, amount)
   ENV1 > VCF_FRQ   +32            ENV2 > VCA2_VOL  +63         
```

# DECIMAL/HEXADECIMAL/BINARY CONVERSION TABLE (unsigned values)

| decimal | hexa | binary | decimal | hexa | binary | decimal | hexa | binary | decimal | hexa | binary |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 0 | 0 | 0 | 64 | 40 | 1000000 | 128 | 80 | 10000000 | 192 | c0 | 11000000 |
| 1 | 1 | 1 | 65 | 41 | 1000001 | 129 | 81 | 10000001 | 193 | c1 | 11000001 |
| 2 | 2 | 10 | 66 | 42 | 1000010 | 130 | 82 | 10000010 | 194 | c2 | 11000010 |
| 3 | 3 | 11 | 67 | 43 | 1000011 | 131 | 83 | 10000011 | 195 | c3 | 11000011 |
| 4 | 4 | 100 | 68 | 44 | 1000100 | 132 | 84 | 10000100 | 196 | c4 | 11000100 |
| 5 | 5 | 101 | 69 | 45 | 1000101 | 133 | 85 | 10000101 | 197 | c5 | 11000101 |
| 6 | 6 | 110 | 70 | 46 | 1000110 | 134 | 86 | 10000110 | 198 | c6 | 11000110 |
| 7 | 7 | 111 | 71 | 47 | 1000111 | 135 | 87 | 10000111 | 199 | c7 | 11000111 |
| 8 | 8 | 1000 | 72 | 48 | 1001000 | 136 | 88 | 10001000 | 200 | c8 | 11001000 |
| 9 | 9 | 1001 | 73 | 49 | 1001001 | 137 | 89 | 10001001 | 201 | c9 | 11001001 |
| 10 | a | 1010 | 74 | 4a | 1001010 | 138 | 8a | 10001010 | 202 | ca | 11001010 |
| 11 | b | 1011 | 75 | 4b | 1001011 | 139 | 8b | 10001011 | 203 | cb | 11001011 |
| 12 | c | 1100 | 76 | 4c | 1001100 | 140 | 8c | 10001100 | 204 | cc | 11001100 |
| 13 | d | 1101 | 77 | 4d | 1001101 | 141 | 8d | 10001101 | 205 | cd | 11001101 |
| 14 | e | 1110 | 78 | 4e | 1001110 | 142 | 8e | 10001110 | 206 | ce | 11001110 |
| 15 | f | 1111 | 79 | 4f | 1001111 | 143 | 8f | 10001111 | 207 | cf | 11001111 |
| 16 | 10 | 10000 | 80 | 50 | 1010000 | 144 | 90 | 10010000 | 208 | d0 | 11010000 |
| 17 | 11 | 10001 | 81 | 51 | 1010001 | 145 | 91 | 10010001 | 209 | d1 | 11010001 |
| 18 | 12 | 10010 | 82 | 52 | 1010010 | 146 | 92 | 10010010 | 210 | d2 | 11010010 |
| 19 | 13 | 10011 | 83 | 53 | 1010011 | 147 | 93 | 10010011 | 211 | d3 | 11010011 |
| 20 | 14 | 10100 | 84 | 54 | 1010100 | 148 | 94 | 10010100 | 212 | d4 | 11010100 |
| 21 | 15 | 10101 | 85 | 55 | 1010101 | 149 | 95 | 10010101 | 213 | d5 | 11010101 |
| 22 | 16 | 10110 | 86 | 56 | 1010110 | 150 | 96 | 10010110 | 214 | d6 | 11010110 |
| 23 | 17 | 10111 | 87 | 57 | 1010111 | 151 | 97 | 10010111 | 215 | d7 | 11010111 |
| 24 | 18 | 11000 | 88 | 58 | 1011000 | 152 | 98 | 10011000 | 216 | d8 | 11011000 |
| 25 | 19 | 11001 | 89 | 59 | 1011001 | 153 | 99 | 10011001 | 217 | d9 | 11011001 |
| 26 | 1a | 11010 | 90 | 5a | 1011010 | 154 | 9a | 10011010 | 218 | da | 11011010 |
| 27 | 1b | 11011 | 91 | 5b | 1011011 | 155 | 9b | 10011011 | 219 | db | 11011011 |
| 28 | 1c | 11100 | 92 | 5c | 1011100 | 156 | 9c | 10011100 | 220 | dc | 11011100 |
| 29 | 1d | 11101 | 93 | 5d | 1011101 | 157 | 9d | 10011101 | 221 | dd | 11011101 |
| 30 | 1e | 11110 | 94 | 5e | 1011110 | 158 | 9e | 10011110 | 222 | de | 11011110 |
| 31 | 1f | 11111 | 95 | 5f | 1011111 | 159 | 9f | 10011111 | 223 | df | 11011111 |
| 32 | 20 | 100000 | 96 | 60 | 1100000 | 160 | a0 | 10100000 | 224 | e0 | 11100000 |
| 33 | 21 | 100001 | 97 | 61 | 1100001 | 161 | a1 | 10100001 | 225 | e1 | 11100001 |
| 34 | 22 | 100010 | 98 | 62 | 1100010 | 162 | a2 | 10100010 | 226 | e2 | 11100010 |
| 35 | 23 | 100011 | 99 | 63 | 1100011 | 163 | a3 | 10100011 | 227 | e3 | 11100011 |
| 36 | 24 | 100100 | 100 | 64 | 1100100 | 164 | a4 | 10100100 | 228 | e4 | 11100100 |
| 37 | 25 | 100101 | 101 | 65 | 1100101 | 165 | a5 | 10100101 | 229 | e5 | 11100101 |
| 38 | 26 | 100110 | 102 | 66 | 1100110 | 166 | a6 | 10100110 | 230 | e6 | 11100110 |
| 39 | 27 | 100111 | 103 | 67 | 1100111 | 167 | a7 | 10100111 | 231 | e7 | 11100111 |
| 40 | 28 | 101000 | 104 | 68 | 1101000 | 168 | a8 | 10101000 | 232 | e8 | 11101000 |
| 41 | 29 | 101001 | 105 | 69 | 1101001 | 169 | a9 | 10101001 | 233 | e9 | 11101001 |
| 42 | 2a | 101010 | 106 | 6a | 1101010 | 170 | aa | 10101010 | 234 | ea | 11101010 |
| 43 | 2b | 101011 | 107 | 6b | 1101011 | 171 | ab | 10101011 | 235 | eb | 11101011 |
| 44 | 2c | 101100 | 108 | 6c | 1101100 | 172 | ac | 10101100 | 236 | ec | 11101100 |
| 45 | 2d | 101101 | 109 | 6d | 1101101 | 173 | ad | 10101101 | 237 | ed | 11101101 |
| 46 | 2e | 101110 | 110 | 6e | 1101110 | 174 | ae | 10101110 | 238 | ee | 11101110 |
| 47 | 2f | 101111 | 111 | 6f | 1101111 | 175 | af | 10101111 | 239 | ef | 11101111 |
| 48 | 30 | 110000 | 112 | 70 | 1110000 | 176 | b0 | 10110000 | 240 | f0 | 11110000 |
| 49 | 31 | 110001 | 113 | 71 | 1110001 | 177 | b1 | 10110001 | 241 | f1 | 11110001 |
| 50 | 32 | 110010 | 114 | 72 | 1110010 | 178 | b2 | 10110010 | 242 | f2 | 11110010 |
| 51 | 33 | 110011 | 115 | 73 | 1110011 | 179 | b3 | 10110011 | 243 | f3 | 11110011 |
| 52 | 34 | 110100 | 116 | 74 | 1110100 | 180 | b4 | 10110100 | 244 | f4 | 11110100 |
| 53 | 35 | 110101 | 117 | 75 | 1110101 | 181 | b5 | 10110101 | 245 | f5 | 11110101 |
| 54 | 36 | 110110 | 118 | 76 | 1110110 | 182 | b6 | 10110110 | 246 | f6 | 11110110 |
| 55 | 37 | 110111 | 119 | 77 | 1110111 | 183 | b7 | 10110111 | 247 | f7 | 11110111 |
| 56 | 38 | 111000 | 120 | 78 | 1111000 | 184 | b8 | 10111000 | 248 | f8 | 11111000 |
| 57 | 39 | 111001 | 121 | 79 | 1111001 | 185 | b9 | 10111001 | 249 | f9 | 11111001 |
| 58 | 3a | 111010 | 122 | 7a | 1111010 | 186 | ba | 10111010 | 250 | fa | 11111010 |
| 59 | 3b | 111011 | 123 | 7b | 1111011 | 187 | bb | 10111011 | 251 | fb | 11111011 |
| 60 | 3c | 111100 | 124 | 7c | 1111100 | 188 | bc | 10111100 | 252 | fc | 11111100 |
| 61 | 3d | 111101 | 125 | 7d | 1111101 | 189 | bd | 10111101 | 253 | fd | 11111101 |
| 62 | 3e | 111110 | 126 | 7e | 1111110 | 190 | be | 10111110 | 254 | fe | 11111110 |
| 63 | 3f | 111111 | 127 | 7f | 1111111 | 191 | bf | 10111111 | 255 | ff | 11111111 |
