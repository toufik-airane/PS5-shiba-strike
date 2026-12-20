<p align="center">
  <img src="docs/screenshots/title.png" alt="Shiba Strike title screen: Viku and the squadron’s fighter over the harbor at sunset" width="640">
</p>

<p align="center">
  <strong>PS5 homebrew &nbsp;·&nbsp; Vertical shoot ’em up &nbsp;·&nbsp; 1 player &nbsp;·&nbsp; 1080p</strong><br>
  <strong><a href="https://github.com/toufik-airane/PS5-shiba-strike/releases/latest/download/ShibaStrike-PS5.zip">Download for PS5 (ZIP)</a></strong> &nbsp;·&nbsp;
  <a href="https://github.com/toufik-airane/PS5-shiba-strike/releases/latest">Installation instructions &amp; release notes</a>
</p>

<p align="center">
  <a href="#screenshots">Screenshots</a> &nbsp; / &nbsp;
  <a href="#controls">Controls</a> &nbsp; / &nbsp;
  <a href="#build-for-ps5">Build for PS5</a> &nbsp; / &nbsp;
  <a href="#play-on-desktop">Play on desktop</a>
</p>

In **Shiba Strike**, you fly as **Viku**, Squadron 07’s flight lead, inspired by a real Shiba Inu. **Lyra** scouts ahead and warns you when a fortress is closing in. **Luna** navigates and guides you to the next zone.

<p align="center">
  <img src="docs/squadron.png" alt="Squadron 07: Viku in a red scarf, Lyra with flight goggles and Luna with a crescent-moon bow" width="804">
</p>

Fight through **six zones**. Chase fighters across Azure Bay and the Amber Sea, weave through ice floes in Glacier Strait, then cross the night canals of Neon Delta and the lava rivers of Rift Caldera on your way to High Orbit.

Each zone ends with a flying fortress. Break both wing cannons to expose the reactor. Slip out of the red lanes before the beams fire: Kraken locks onto two lanes at once, and Seraph covers three.

## Screenshots

<table>
  <tr>
    <td width="50%" align="center">
      <a href="docs/screenshots/azure-bay.png"><img src="docs/screenshots/azure-bay.png" alt="Viku opening fire over the islands and docks of Azure Bay"></a><br>
      <strong>Azure Bay</strong> · First contact
    </td>
    <td width="50%" align="center">
      <a href="docs/screenshots/manta.png"><img src="docs/screenshots/manta.png" alt="The first flying fortress above Azure Bay"></a><br>
      <strong>Manta</strong> · Wing cannons
    </td>
  </tr>
  <tr>
    <td align="center">
      <a href="docs/screenshots/amber-sea.png"><img src="docs/screenshots/amber-sea.png" alt="Lyra calling in a warning about Colossus over the orange desert of the Amber Sea"></a><br>
      <strong>Amber Sea</strong> · Lyra on the radio
    </td>
    <td align="center">
      <a href="docs/screenshots/glacier-strait.png"><img src="docs/screenshots/glacier-strait.png" alt="A dogfight over the blue ice of Glacier Strait"></a><br>
      <strong>Glacier Strait</strong> · Ice patrol
    </td>
  </tr>
  <tr>
    <td align="center">
      <a href="docs/screenshots/neon-delta.png"><img src="docs/screenshots/neon-delta.png" alt="Squadron 07 flying through city lights and canals"></a><br>
      <strong>Neon Delta</strong> · Night raid
    </td>
    <td align="center">
      <a href="docs/screenshots/kraken.png"><img src="docs/screenshots/kraken.png" alt="Kraken firing its twin beams over Neon Delta"></a><br>
      <strong>Kraken</strong> · Double beam
    </td>
  </tr>
  <tr>
    <td align="center">
      <a href="docs/screenshots/rift-caldera.png"><img src="docs/screenshots/rift-caldera.png" alt="Viku above the lava rivers of Rift Caldera"></a><br>
      <strong>Rift Caldera</strong> · Into the fire
    </td>
    <td align="center">
      <a href="docs/screenshots/seraph.png"><img src="docs/screenshots/seraph.png" alt="The final duel with Seraph in orbit above the planet"></a><br>
      <strong>High Orbit</strong> · Taking on Seraph
    </td>
  </tr>
</table>

## Controls

| Action | DualSense | Keyboard |
| --- | --- | --- |
| Move | Left stick or D-pad | WASD or arrow keys |
| Fire continuously | Hold Cross or R1 | Hold Space or Enter |
| Slow down and focus fire | Hold Circle or L1 | Hold Shift |
| Use a super bomb | Square | B |
| Activate the Sun Lance when ready | Triangle | V |
| Pause or resume | Options | P |
| Confirm / back | Cross / Circle | Enter / Esc |

**Try R1 + L1 against a boss.** Focus pulls the spread into a tight stream and marks the center of your fighter so you can thread it between bullets. Release L1 to sweep the screen again.

**Save the Sun Lance for a crowded screen or an exposed reactor.** Kills, medals and spare weapon upgrades charge the drive. When the gauge reads **READY**, press Triangle for five seconds of Overdrive. Sweep the beam across formations to burn through aircraft and incoming bullets. Keep firing your regular guns at the same time. The lance can’t stop a fortress beam, but a super bomb can.

### Pickups

Fly over a pickup to collect it. The symbol on the crate tells you what’s inside:

- **P / V / L** — Power up, switch to spread, or switch to laser. Spread starts with six shots and reaches fourteen at level five. Lasers pierce enemies they destroy and gain two side beams at level three.
- **M** — The first crate adds twin homing missiles. The second upgrades them to four. Each explosion also hits nearby aircraft.
- **S / + / B** — Pick up a shield, repair one hull point, or restock a super bomb. A bomb clears enemy fire and interrupts a fortress beam.
- **$** — Collect medals to build your combo. Every ten combo points raises the score multiplier.

## Build for PS5

Shiba Strike is written in C. The renderer scales a 640 × 360 pixel-art canvas exactly 3× to fill a 1920 × 1080 display. The game synthesizes its music and sound effects in real time.

You'll need a PS5 that already runs homebrew to play the native build. To compile it, install the [native kit prerequisites](https://github.com/MiladRTX/ps5-homebrew-starter/blob/c3f939230aee18863da1f359e39eb43bf95a056d/kit/README.md#prerequisites), including LLVM 18 with `llvm-config`, and use Bash 4.4 or newer. The artwork packer requires Python 3 with [Pillow](https://pillow.readthedocs.io/en/stable/installation/basic-installation.html).

From the root of this repository, put the tested starter revision in a sibling directory:

```sh
git clone https://github.com/MiladRTX/ps5-homebrew-starter.git ../ps5-homebrew-starter
git -C ../ps5-homebrew-starter switch --detach c3f939230aee18863da1f359e39eb43bf95a056d
make ps5
```

If you already have the kit elsewhere, run `make ps5 KIT=/path/to/ps5-homebrew-starter/kit` instead. The build creates `dist/PPSA99843/`, `dist/ShibaStrike-PS5.zip`, a source archive, and `dist/SHA256.json`. It does not install anything on the console.

## Play on desktop

The desktop version runs the same campaign with SDL2. Install a C11 compiler, Make, Python 3 with Pillow, and the SDL2 development files (`sdl2-config`). No PS5 kit is needed.

```sh
make desktop
./build/shibastrike
```

Run `make test` for the gameplay, controller input, and audio tests. The tests need only Make and a C11 compiler.

## License

Shiba Strike is licensed under [GPL-3.0-or-later](LICENSE). See [Third-party notices](THIRD_PARTY_NOTICES.md) for credits and the terms that apply to the native build tools and dependencies.
