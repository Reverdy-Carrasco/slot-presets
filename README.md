# slot presets

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): save a whole slot and load it on any other. A slot preset holds the synth or drum sound, its envelope, its effect, its LFO **and its sequencer**.

| Hold a slot key to save | SHIFT + slot to load |
|---|---|
| ![The unit's own popup says SAVED](docs/images/saved.png) | ![Folders of slot presets in blue, the presets of KEYS in ochre](docs/images/list.png) |

*Captured in the op1emu emulator.*

> **Version 1 has only been tested in the emulator so far.** The test on a real OP-1 Field is under way.

## Use

| To | Do this |
|---|---|
| **Save a slot** | Hold its key for two seconds. It goes into the folder SNAPSHOT |
| **Open the slot presets** | SHIFT + slot |
| **Choose a folder, load a preset** | Blue knob, ochre knob: each preset loads as you reach it |
| **Create a folder** | SHIFT + T1, in the list |
| **Rename, delete** | T1, or T4 then T4 again. A folder must be empty |
| **Move a preset** | LIFT it, choose a folder, DROP |

Synth and drum have separate lists. While a list has no slot preset, SHIFT + slot opens the unit's sounds, as stock.

## Your sounds and engines

SHIFT + slot now opens the slot presets, so the unit's sounds moved to T1:

![The engines in blue, the sounds of DR.WAVE in ochre](docs/images/sounds.png)

- **SHIFT + T1**: engines and sounds in one list. Blue picks an engine, ochre one of its sounds. Your own folders of sounds are there too. This starts with your first slot preset; before that, the list is stock.
- **Hold T1 for two seconds**: saves the sound alone, as holding a slot key did.

## The sequencer

On a stock unit, the eight slots share one sequencer: it keeps playing when you change slot.

With this pack, **a slot that plays a slot preset has its own sequencer**. Leave the slot and its sequencer is put aside; come back and it returns, with your changes, after a restart too. The other slots still share one.

If the next slot uses another type of sequencer, the sequence stops: play a note to start the new one.

To keep one sequencer for all slots, set **SEQ** to **SHARED** in the PACKS settings (SHIFT + COM, T1). Loading a slot preset then replaces that one sequencer.

## Install

The pack was built and tested with the `base.pack` of open-field commit `f30430a`.

1. Copy [`out/slot presets.pack`](out/slot%20presets.pack) into `user/pk/`.
2. Restart the unit.

If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

## With other packs

- **Engines, effects and LFOs from other packs** are saved with the sound, by open-field itself.
- **Sequencers from other packs:** a slot preset recalls which one was chosen, and whether it was on. It does not keep its notes.
- [fx presets](https://github.com/Reverdy-Carrasco/fx-presets), [lfo presets](https://github.com/Reverdy-Carrasco/lfo-presets) and [sequencer presets](https://github.com/Reverdy-Carrasco/sequencer-presets) work beside it.
- **seqslots** also gives each slot a sequencer. The two have not been tried together: use one or the other.

## Checked in the emulator

- save, load, rename, move and delete, on synth and drum;
- the unit's seven sequencers come back with the same data, after a load and after a change of slot;
- samples and drum kits are copied with the preset; an engine from another pack comes back;
- everything is still there after a restart;
- damaged files, a full list, and loads while notes are held;
- 25 other packs together.

## Limits

- 400 slot presets and 64 folders in all.
- A folder's name uses `a-z`, `0-9`, `_` and `-`, 16 characters at most.
- The screen can freeze for a moment when the sequencer changes with the slot: up to 87 ms measured, with FINGER.
- Not tried yet: changing tape with **tape recall** while slot presets are loaded.

Presets are files in `user/pf/slot-synth/` and `user/pf/slot-drum/`. They stay there if you remove the pack.

## How it works

See [`docs/how-it-works.md`](docs/how-it-works.md).

## Build

In an open-field checkout with the open-xy toolchain, copy `examples/slot-presets/` into its `examples/`, then:

```bash
python3 -I tools/table_build.py --profile examples/slot-presets/profile.json --all
python3 -I tools/pack_build.py card \
    --recipe examples/slot-presets/recipe.json \
    --out examples/slot-presets/slot_presets_card.s
python3 -I tools/pack_build.py build3 \
    --recipe examples/slot-presets/recipe.json \
    --profile examples/slot-presets/profile.json \
    --out "out/slot presets.pack"
```

Built with open-field commit `f30430a` and open-xy commit `f10f6bd`.

No firmware binary is in this repository.
