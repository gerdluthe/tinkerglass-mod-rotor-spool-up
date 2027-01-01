# Rotor Spool-Up (tinkerglass mod for the DJI Goggles 3)

Gives the goggles the sound of a helicopter rotor:

- **Switching on:** the rotor spools up. Blade beats get faster and higher, then two notes say "head speed reached".
  About 3 seconds. [Listen](docs/rotor-hochlauf.wav)
- **Switching off:** the rotor runs out, instead of DJI's three loud notes. Under a second.
  [Listen](docs/rotor-auslauf.wav)

The samples were made on a PC; the goggles' buzzer sounds a little different.

Tested on real DJI Goggles 3 with firmware 01.00.1600.

## Install

You need DJI Goggles 3 with firmware 01.00.1600 and tinkerglass.

1. Download `tinkerglass-mod.zip` from **Releases**. Do not unpack it.
2. Open https://tinkerglass.org/app/ in Chrome or Edge and connect the goggles by USB-C.
3. Turn on *More → Developer mode* and *Show and install untrusted mods*.
4. Pick the ZIP under *Mods → Add or remove mods* and install it.
5. Turn on **Start automatically at power-on** in the overview. Without it, the melody only plays when you start the mods
   by hand.

## Settings

On the goggles, under *More → tinkerglass → Mods → Rotor Spool-Up*. Changes apply at once.

| Setting | What it does |
|---|---|
| **Start-up melody** | The spool-up, on or off. Turning it on plays it once. |
| **Switch-off sound** | *Rotor runs out*, *Two soft notes*, *Silent* or *DJI original*. A new choice plays once. |
| **Mute DJI's repeated beep** | Silences DJI's power-on notes if they sound again when the mods start. |
| **Volume** | 10 to 200 %. A new volume plays once. |

If the Sounds mod is installed with *Apply to all sounds* on, its volume counts too. Set to *Off*, it also silences this mod.

## DJI's own power-on beep stays

It sounds before tinkerglass runs, so a mod can't replace it. The spool-up follows once the mods have started.

**Do not edit `/system/etc/audio/buzzer.json`**, where DJI's notes are stored. The system partition is verified at boot: after
a change the goggles no longer start, and there is no known way to recover them.

## Build and release

- Every push to `main` runs the tests and builds a ZIP (*Actions* → run → *Artifacts*).
- A tag `v<version in mod.json>` publishes it under *Releases*: `git tag v0.2.0 && git push origin v0.2.0`

## License

AGPL-3.0-or-later, see [LICENSE](LICENSE) and [NOTICE](NOTICE). Use at your own risk: changing the goggles can affect your
warranty and DJI account.
