Short:        Yamagi Quake II for MorphOS
Author:       col lawrence gmail com (Yamagi, Szilard Biro)
Uploader:     eliot@exdev.de (Andre Geisler)
Porter:       eliot@exdev.de (Andre Geisler)
Type:         game/shoot
Version:      8.80.1
Architecture: ppc-morphos
Distribution: Aminet
URL:          https://github.com/eliot-exdev/yquake2_mos.git

# About

This is a port of Yamagi Quake II version 8.80 to MorphOS.
It provides software and OpenGL 1.2 renderer and uses SDL2.
The game.so, ref_soft.so and ref_gl1.so are linked statically.
I just tested the main game and not the multiplayer part or
any mods.

# Requirements

- MorphOS 3.22, OpenGL 1.2 compatible gfx card
- Original game data in baseq2

# Changelog

- 8.80.1 2026-12-20
 - removed check for root rights on MorphOS

- 8.80 2026-12-19
 - initial port for MorphOS based on Yamagi Quake II version 8.80
