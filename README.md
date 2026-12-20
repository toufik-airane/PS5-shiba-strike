<p align="center">
  <img src="docs/screenshots/title.png" alt="Shiba Strike title screen: Lyra and her fighter over the harbor at sunset" width="640">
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

**Shiba Strike** puts you in the cockpit of Squadron 07’s lead fighter. Fly as **Lyra**, a pilot inspired by a real Shiba Inu, with **Kiko** scouting ahead and **Yuki** on navigation. Your route takes you from the islands of Azure Bay, across the refineries of the Amber Sea, and into High Orbit.

Each zone ends with a flying fortress. Destroy both wing cannons to expose the reactor. When the red line locks onto your fighter, slip sideways before the beam fires.

## Screenshots

<table>
  <tr>
    <td width="50%" align="center">
      <a href="docs/screenshots/azure-bay.png"><img src="docs/screenshots/azure-bay.png" alt="Twin guns and two angled shots firing at the first formation over a tropical harbor"></a><br>
      <strong>Azure Bay</strong> · First contact
    </td>
    <td width="50%" align="center">
      <a href="docs/screenshots/manta.png"><img src="docs/screenshots/manta.png" alt="Lyra’s blue laser striking Manta’s exposed reactor alongside the fortress’s red beam"></a><br>
      <strong>Manta</strong> · Laser duel
    </td>
  </tr>
  <tr>
    <td align="center">
      <a href="docs/screenshots/amber-sea.png"><img src="docs/screenshots/amber-sea.png" alt="Kiko calling in a warning about Colossus over the orange desert of the Amber Sea"></a><br>
      <strong>Amber Sea</strong> · Kiko on the radio
    </td>
    <td align="center">
      <a href="docs/screenshots/seraph.png"><img src="docs/screenshots/seraph.png" alt="A fan of blue shots breaking Seraph’s left cannon above the curve of the planet"></a><br>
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
| Pause or resume | Options | P |
| Confirm / back | Cross / Circle | Enter / Esc |

**Try R1 + L1 against a boss.** Focus pulls the spread into a tight stream and marks the center of your fighter so you can thread it between bullets. Release L1 to sweep the screen again.

### Pickups

Fly over a pickup to collect it. The symbol on the crate tells you what’s inside:

- **P / V / L** — Power up, switch to spread, or switch to laser. At full power, spread fires ten shots per volley. A laser pulse keeps going through enemies it destroys.
- **M** — Add twin homing missiles. Their explosions hit nearby aircraft too.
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
