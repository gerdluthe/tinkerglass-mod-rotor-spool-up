# Rotor Spool-Up (tinkerglass-Mod für die DJI Goggles 3)

Spielt beim Start der Brille einen Rotor-Hochlauf: Rotorschläge, die immer schneller und höher werden, dann zwei Töne für
„Drehzahl erreicht“. Dauer etwa 3 Sekunden. [Hörprobe](docs/rotor-hochlauf.wav) (am PC nachgebildet, auf der Brille klingt
es etwas anders).

> **Alpha.** Auf dem PC getestet, **auf der Brille noch nicht**.

DJIs eigener Ton beim Einschalten bleibt: tinkerglass startet erst danach.

## Installieren

Voraussetzung: DJI Goggles 3 mit Firmware 01.00.1600 und tinkerglass.

1. Unter **Releases** `tinkerglass-mod.zip` herunterladen. Nicht entpacken.
2. https://tinkerglass.org/app/ in Chrome oder Edge öffnen und die Brille per USB-C verbinden.
3. *More → Developer mode* und *Show and install untrusted mods* einschalten.
4. Unter *Mods → Add or remove mods* die ZIP-Datei wählen und installieren.
5. In der Übersicht **Start automatically at power-on** einschalten. Sonst kommt die Melodie erst, wenn du die Mods von
   Hand startest.

## Einstellungen

Auf der Brille unter *More → tinkerglass → Mods → Rotor Spool-Up*:

- **Start-up melody:** an oder aus. Beim Einschalten spielt sie einmal zur Probe.
- **Volume:** 10 bis 200 %. Jede Änderung spielt einmal zur Probe.

Ist der Mod „Sounds“ installiert und dort *Apply to all sounds* an, gilt dessen Lautstärke zusätzlich. Steht er auf
*Off*, bleibt auch diese Melodie stumm.

Nutzung auf eigene Gefahr. Änderungen an der Brille können Garantie und DJI-Konto betreffen.

## In English

Plays a helicopter rotor spooling up when the DJI Goggles 3 start: blade beats that get faster and higher, then two notes
for “head speed reached”, about 3 seconds. DJI's own power-on beep stays. Needs firmware 01.00.1600 and tinkerglass.
Download `tinkerglass-mod.zip` from **Releases**, turn on *Developer mode* and *Show and install untrusted mods* in the
tinkerglass app, pick the ZIP under *Mods → Add or remove mods*, then turn on **Start automatically at power-on**. Switch and
volume are in the mod's settings on the goggles; a change plays once as a preview. Alpha: not yet tested on real goggles.
Use at your own risk.

## Bauen und veröffentlichen

- Jeder Push auf `main` testet und baut eine ZIP (*Actions* → Lauf → *Artifacts*).
- Ein Tag `v<Version aus mod.json>` veröffentlicht sie unter *Releases*: `git tag v0.1.0 && git push origin v0.1.0`
