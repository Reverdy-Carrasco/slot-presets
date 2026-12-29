# slot presets

Save a whole slot, and load it on any other: the sound, its envelope, its effect, its LFO and its sequencer.

![Folders of slot presets, and the presets of KEYS](docs/images/manual-list.png)

## Save a slot

Hold the slot's key for two seconds.

![The popup says SAVED](docs/images/manual-saved.png)

The preset goes into the folder SNAPSHOT, named after the date.

## Load a slot preset

`shift` + the slot's key

- `blue`: choose a folder
- `ochre`: load a preset, as you reach it

Synth and drum have separate lists. While a list is empty, the unit's sounds open instead.

## Folders

In the list:

- `shift` + `T1`: create a folder
- `lift`, choose a folder, `drop`: move a preset

## Rename or delete

In the list, press `T1` to rename.

![The name editor](docs/images/manual-rename.png)

- `blue`: move along the name
- `ochre`: change the letter

`T1` confirms, `T3` cancels.

To delete, press `T4`, then `T4` again to confirm, or `T3` to cancel. A folder can be renamed or deleted when it is empty.

## Your sounds and engines

`shift` + `T1`

![Engines, and the sounds of DR.WAVE](docs/images/manual-sounds.png)

- `blue`: choose an engine, or a folder of sounds
- `ochre`: load a sound

This list starts with your first slot preset.

To save a sound alone, hold `T1` for two seconds.

## The sequencer

Each slot has its own sequencer, or none. It comes back with the slot, with your changes.

A slot without one is silent. Turn it on, or pick a type, and the slot keeps it.

With the pack tape recall, each tape keeps its slots' sequencers.

> If the next slot uses another type of sequencer, the sequence stops. Play a note to start the new one.

## Export a tape

In the MTP mode, a tape's folder holds `sequencers.json`, with the sequencers of its slots. Copy the whole folder to keep them with the tape.

> The sequencers come back with the tape's sounds. This needs a version of the pack tape recall that exports sounds: version 9 does not.

## Good to know

- You can keep 400 slot presets, in 64 folders.
- For a sequencer from another pack, the preset recalls which one was chosen, not its notes.
