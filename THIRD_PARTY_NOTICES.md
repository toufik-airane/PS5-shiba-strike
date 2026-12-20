# Third-party notices

## Application and native integration

Shiba Strike is licensed GPL-3.0-or-later. Its native platform, desktop host, pixel primitives, lettering, lifecycle, title metadata and build tooling derive from the author's Gloamvault and [toufik-airane/PS5-clock (Aurora Clock)](https://github.com/toufik-airane/PS5-clock), GPL-3.0-or-later.

Native display/controller integration is adapted from [MiladRTX/ps5-homebrew-starter](https://github.com/MiladRTX/ps5-homebrew-starter), revision `c3f939230aee18863da1f359e39eb43bf95a056d`, particularly `app/src/screen.cpp`, `screen.hpp`, and `pad.cpp`. Those files derive display work from BlackBearReloaded's ps5-native-app-boilerplate, Copyright (C) 2026 BlackBearReloaded, with starter changes by MiladRTX. Retain their source notices.

Some public ABI declarations were cross-referenced against [SvenGDK/SharpProspero](https://github.com/SvenGDK/SharpProspero) `Interop/VideoOut`, `Kernel`, `Pad`, and `UserService` bindings, Copyright (C) 2026 SvenGDK, GPL-3.0-or-later. The native source retains this attribution. The exact reference revision for those declarations was not recorded; no SharpProspero implementation or binary is bundled.

The native and SDL audio adapters follow the starter's `app/src/sound.cpp` and `app/sim/sound_sim.cpp` (GPL-3.0-or-later). The AudioOut approach derives from ProsperoStore's `audio_out.cpp`, Copyright (C) 2026 BlackBearReloaded. The music, effects and synthesizer are original to Shiba Strike.

## Native build kit and SDK (external build inputs)

The verified starter revision includes BlackBearReloaded's GPL-3.0-or-later native app kit. The kit supplies startup/linker/module-conversion tools and generates its own clean-room `libc.prx`. It is not a proprietary Sony runtime. The kit's `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `docs/RUNTIME_SHIM.md` describe its code and dependencies.

The kit's setup scripts pin the public [ps5-payload-dev SDK](https://github.com/ps5-payload-dev/sdk) v0.42 and zlib 1.3.2 with archive checksums. Retain the SDK and its component notices when distributing compiled artifacts. LLVM/Clang and host build utilities are external tools and are not vendored here.

The application source archive intentionally does not vendor the entire kit/SDK. Distributing app binaries and their generated loader companion requires supplying the applicable corresponding source and build inputs, not only this application's source archive.

## Desktop build

The desktop version links against an external installation of [SDL2](https://www.libsdl.org/), distributed under the zlib license. SDL2 is not bundled in the source or native title.

## Project assets

The Shiba Strike icon and artwork were created for this project and are distributed under the project license. The lead pilot is an original illustration inspired by a personal photograph of a Shiba Inu. The photograph is not included. Pillow is used to pack the artwork at build time, not at runtime. No Sony artwork, third-party game assets, firmware modules, account data, or console logs are included in this source repository.
