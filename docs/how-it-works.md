# How it works

A sound saved by the unit already holds the engine, the envelope, the effect and the LFO. Only the sequencer was missing. This pack keeps the two side by side, and shows them in the unit's own browser, with rows of its own.

It changes eight places of the firmware. The loader checks each place before changing it. Addresses are for the stock `os.ldr` 1.7.3, SHA-256 `d134eb1ac7ad88e8370d988329cd5d7419f016005b1d269034f9cf7166fad0ec`.

| Address | What the pack does there |
|---|---|
| `0x8c0d5de4`, `0x8c0b6f0c` | SHIFT + slot, synth and drum: opens the slot presets |
| `0x8c0d620c`, `0x8c0b7490` | SHIFT + T1, synth and drum: opens engines and sounds in one list |
| `0x8c0ce6dc` | The count of a slot key held: tells it of T1 held |
| `0x8c0cdebc` | The save at the end of that count: saves a slot preset, or a sound for T1 |
| `0x8fcaf6dc` | MTP mode, a tape's folder being filled: adds `sequencers.json` |
| `0x8fcbbb08` | MTP mode, a file of that folder looked for by its name: answers for `sequencers.json` |

Source: `slot_presets.cpp`, `slot_presets.s`.

- **The sound** is written and read by open-field (`op1f_sound_save`, `op1f_sound_load`), with its sample and what other packs keep on it.
- **The sequencer** is a file beside it: its type, on or off, and the JSON the firmware itself writes for that sequencer in `user/op1.json`.
- **A sequencer for each slot.** At a change of slot, the one that plays is written to `user/pf/slot-seq/`, and the new slot's is read. `t<N>-synth-<slot>.json` is a slot's on tape N; `t<N>-synth-<slot>-<type>.json` its other types, brought one a frame behind the one in play. A slot with no file has the sequencer off, and the unit's memory is emptied for it.
- **The old sequence stops at once.** As a slot's key goes down, the pack clears the byte the player asks at every step (`0x84d1ccc8` drum, `0x84d1ccc9` synth). The files are read after that.
- **Tapes.** The pack keeps a number with each tape (`op1f_value_set`), and `t<N>.bin` says what its slots play. After a change of tape, a slot takes the new tape's sequencer when a sound the owner did not pick is loaded onto it: tape recall bringing the tape's own back. Without such a pack the sounds stay, and so do the sequencers. A side that was not opened since then still plays the last tape's: bit `0x80` of its `on` in `slots.bin` says so, also after a restart, and nothing of it is written to the slot. A tape whose slots point at another tape's files gets copies of its own when it is made or loaded. A slot that plays another tape's sequencer (PER TAPE off) is left alone until it is written on. Then it goes to files of no tape, `t65535-...`, and when a tape brings its sounds again, those notes go to the tape they were written on. A pick in the unit's own list is seen through a copy of its observer's table, and counts as the owner's.
- **Export.** `sequencers.json` is written as the MTP mode opens: the slots' files, put one after another as they stand. The COM key first saves what plays.
- **Import.** A file the computer brings waits as `in<P>.json`, P the tape's place. When that tape is loaded it gets a new number, and the file is cut into the slots' files, a part each frame. A copy of a tape goes the same way.
- **Restart.** The unit does not keep whether the sequencer was on. The pack notes it, and turns a slot's own back on at the start.
- **Keys and knobs in the list.** The browser's controller is one object, made once. At the first list, the pack gives it a copy of its table of functions, with three of ours in it. They pass on every list that is not our own.
- **Files.** `<folder>/<name>.json` is the sound, `.raw` its sample, `.seq` the sequencer.
- **Threads.** The browser, the popup and the switch of a sequencer run on the key thread. Files and the sequencers' data belong to the display thread.
