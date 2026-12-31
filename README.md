# slot presets

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field (OS 1.7.3): save a whole slot and load it on any other. A slot preset holds the synth or drum sound, its envelope, its effect, its LFO **and its sequencer**.

| Hold a slot key to save | SHIFT + slot to load |
|---|---|
| ![The unit's own popup says SAVED](docs/images/saved.png) | ![Folders of slot presets in blue, the presets of KEYS in ochre](docs/images/list.png) |

*Captured in the op1emu emulator.*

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

With this pack, **each slot has its own sequencer, or none**. Leave the slot and its sequencer is put aside; come back and it returns, with your changes, after a restart too. A slot without one stays silent: its SEQ page opens on ENDLESS, empty. It gets its own as soon as you turn it on or pick another type.

A slot preset saved without a sequencer loads without one.

With **tape recall**, which gives each tape its own sounds, each tape keeps its slots' sequencers too. A new tape begins with the sounds and the sequencers that play.

If the next slot uses another type of sequencer, the sequence stops: play a note to start the new one.

## Export and import a tape

> **Not complete with the published tape recall.** The sequencers of an imported tape come back with its sounds, and tape recall 9, the published version, does not export sounds. This part waits for a version of tape recall that does.

In the MTP mode, each tape's folder also shows `sequencers.json`: the sequencers of its 16 slots. Copy the whole folder, and they travel with the tape, to the same unit or to another one.

- With a tape recall that exports sounds, turn that setting on for the export and for the import.
- An imported tape is independent of the one it came from. So is a copy made on the unit.

## Install

The pack was built and tested with the `base.pack` of open-field commit `f30430a`.

1. Copy [`out/slot presets.pack`](out/slot%20presets.pack) into `user/pk/`.
2. Restart the unit.

If the unit does not start, hold `Help` at boot to disable all packs, then delete the file.

## With other packs

- **Engines, effects and LFOs from other packs** are saved with the sound, by open-field itself.
- **Sequencers from other packs:** a slot preset recalls which one was chosen, and whether it was on. It does not keep its notes.
- [fx presets](https://github.com/Reverdy-Carrasco/fx-presets), [lfo presets](https://github.com/Reverdy-Carrasco/lfo-presets) and [sequencer presets](https://github.com/Reverdy-Carrasco/sequencer-presets) work beside it.
- **tape recall**: works beside it, version 9 included; the sequencers follow the tape.
- **seqslots**, by hasis, came first with the idea of a sequencer for each slot: it brings back which one a synth slot uses. In the emulator, the two run side by side. slot presets does that part already, notes included.

Version 5 was tried on an OP-1 Field, export and import of a tape included, with a tape recall not published yet.

Version 6 fixes two cases where notes were lost with tape recall. It was checked in the emulator, then tried on an OP-1 Field. Coming from version 5, open the synth side and the drum side once before you install it.

Version 7 fixes two more, both met with tape recall's PER TAPE turned off or right after a new tape is made. Notes you write on a slot that still plays another tape's sequencer no longer change that tape: when PER TAPE is on again, they go with the tape they were written on. It was checked in the emulator, then tried on an OP-1 Field.

## Checked in the emulator

- save, load, rename, move and delete, on synth and drum;
- the unit's seven sequencers come back with the same data, after a load and after a change of slot;
- samples and drum kits are copied with the preset; an engine from another pack comes back;
- everything is still there after a restart, and the sequencer is on again if it was on;
- changing tape with tape recall, back and forth between two tapes (synth side);
- a tape exported, imported beside the original or on another unit, copied, deleted; a `sequencers.json` cut short or unreadable;
- damaged files, a full list, and loads while notes are held;
- 25 other packs together.

## Limits

- 400 slot presets and 64 folders in all.
- A folder's name uses `a-z`, `0-9`, `_` and `-`, 16 characters at most.
- The screen can freeze for a moment when the sequencer changes with the slot: up to 87 ms measured, with FINGER.
- PATTERN: its direction is not kept over a restart. The stock unit does the same.
- Coming from version 1 or 2, the sequencer the slots shared goes to the slot in play at the first start; the others that used it are empty.
- An exported tape does not carry your slot presets themselves, only the names of those its slots play.
- A tape exported with version 4 or older has no `sequencers.json`: export it again.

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

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field).
