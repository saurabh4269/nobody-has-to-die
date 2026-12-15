# Transcript check: Nobody Has To Die (final cut)

Every narration line transcribed back with ElevenLabs speech-to-text (`scribe_v1`), twice:
- **dry**: the voice clip alone (`vo_final/`, take seed 23 after `atempo=1.07`);
- **mix**: the same line's window cut from the finished `nobody-has-to-die.mp4` (music and effects included), by `tools/mixcheck.py`.

Match = word-sequence similarity with audio tags and fillers ignored; a line fails below 0.80. Digits are spelled differently by the transcriber ("98" vs "ninety-eight", "2:00 a.m."), which is why c25 and c26 score under 1.00.

**Result: 27/27 pass dry, 27/27 pass in the final mix.** Tags heard as performed: gasp (c02), laugh (c11), hiccup (c11, dry), cough (c21), chuckles (c20, c27).

| id | film | script | dry | mix | heard in the final mix |
|---|---|---|---|---|---|
| c01 | 0:00.00 | Big red button, contestant. [excited] Hit it! | 1.00 | 1.00 | Big red button. Contestant. Hit it. |
| c02 | 0:02.72 | [gasps] Oh no. | 1.00 | 1.00 | [gasps] Oh, no. |
| c03 | 0:03.98 | Rewind! | 1.00 | 1.00 | Rewind. |
| c04 | 0:04.70 | Or... here's what you could win! | 1.00 | 1.00 | Or, here's what you could win. |
| c05 | 0:07.35 | Welcome to... Nobody Has To Die! | 1.00 | 1.00 | Welcome to Nobody Has To Die. |
| c06 | 0:10.15 | [exhales] Something freezes. What do you do? Yeah. You force-quit it. | 1.00 | 1.00 | [sighs] Something freezes. What do you do? Yeah, you force quit it. |
| c07 | 0:15.32 | Kill it! | 1.00 | 1.00 | Kill it. |
| c08 | 0:16.10 | It's back. | 1.00 | 1.00 | It's back. |
| c09 | 0:16.82 | Kill it! | 1.00 | 1.00 | Kill it. |
| c10 | 0:17.68 | Back. | 1.00 | 1.00 | back. |
| c11 | 0:18.90 | [laughs] Folks, it's on its fourth life! [hiccups] Excuse me. | 1.00 | 1.00 | [laughs] Folks, it's on its fourth life. Excuse me. |
| c12 | 0:24.00 | The guy with the life ring? The caretaker. Something dies, he brings it back. | 1.00 | 1.00 | The guy with the life ring, the caretaker. Something dies, he brings it back. |
| c13 | 0:29.50 | So the hammer loses. Don't out-kill the lifeguard. Ask him. | 1.00 | 1.00 | So the hammer loses. Don't out-kill the lifeguard. Ask him. |
| c14 | 0:34.05 | Stopped. Nobody got hurt. | 1.00 | 1.00 | Stopped. Nobody got hurt. |
| c15 | 0:35.95 | Round two: Gridlock! Everyone's on hold, waiting on the next guy. And Driver? Juggling. Never answering. | 1.00 | 1.00 | Round two, gridlock. Everyone's on hold, waiting on the next guy. And driver? Juggling, never answering. |
| c16 | 0:44.50 | The one who looks broken? Almost never the one you fix. Follow the string. | 1.00 | 1.00 | The one who looks broken, almost never the one you fix. Follow the string. |
| c17 | 0:49.90 | [whispers] Oh, and one more thing. | 1.00 | 1.00 | Oh, and one more thing. |
| c18 | 0:52.00 | [whispers] These aren't drawings. | 1.00 | 1.00 | These aren't drawings. |
| c19 | 0:53.70 | Every critter is a real process, on a real QNX system. Same names. Same chain. | 1.00 | 1.00 | Every critter is a real process on a real QNX system. Same names, same chain. |
| c20 | 0:59.80 | When Driver flopped? A real process died. And the game left a note. "Nobody had to die here." [laughs] Rude. Fair... but rude. | 1.00 | 1.00 | When Driver flopped, a real process died, and the game left a note. Nobody had to die here. [chuckles] Rude. Fair, but rude. |
| c21 | 1:10.60 | [coughs] Okay! Second try. Planner's call is the only one a signal can cut. | 1.00 | 1.00 | [coughs] Okay, second try. Planner's call is the only one a signal can cut. |
| c22 | 1:15.80 | So. One tap on the shoulder. To Planner. | 1.00 | 1.00 | So, one tap on the shoulder to planner. |
| c23 | 1:19.15 | Planner hangs up, the reply ripples back... [excited] and UI gets its answer! | 1.00 | 1.00 | Planner hangs up, the reply ripples back, and UI gets its answer. |
| c24 | 1:26.75 | Five friends. Five alive. One signal. Nobody had to die. | 1.00 | 1.00 | Five friends, five alive, one signal. Nobody had to die. |
| c25 | 1:31.20 | Every tempting wrong move? A test that can't win. Eight levels. Ninety-eight checks... ninety-eight passes. | 0.81 | 0.81 | Every tempting wrong move, a test that can't win. Eight levels, 98 checks, 98 passes. |
| c26 | 1:39.75 | So next time something freezes at two a.m.? Skip the hammer. Follow the string. | 0.97 | 0.97 | So next time something freezes at 2:00 a.m., skip the hammer. Follow the string. |
| c27 | 1:45.40 | Nobody Has To Die. Boots right on your laptop. Bring snacks! [laughs] | 1.00 | 1.00 | Nobody has to die. Boots right on your laptop. Bring snacks. [laughing] |

Earlier rounds (kept in `renders/mix_r1/check.md`): in r1, c03 "Rewind!" was masked by the rewind squeal and the wah-wah/aww tails (heard only "[laughs]"), and c22 lost "Planner" under the zap. Fixed in r2 by lowering those effects and ducking all effects 6 dB under the voice.
Earlier takes: seed 7 turned the [hiccups] tag into a burp and had "kernel" heard as "colonel" in a longer draft; both lines were rewritten or re-seeded.
