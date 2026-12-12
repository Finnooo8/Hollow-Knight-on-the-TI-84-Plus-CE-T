# Hollow Knight – TI-84 Plus CE-T

A Hollow Knight-inspired boss fight for the TI-84 Plus CE-T, written in C using the CE C/C++ Toolchain (CEdev).

The project recreates the fight against Hornet, bringing Hollow Knight-inspired combat, animations and mechanics to a graphing calculator.

## Features

- **Hornet boss fight** – Fight Hornet with her own set of attacks and abilities.
- **Three difficulty modes** – Attuned, Ascended and Radiant.
- **Combat system** – Slash, pogo and directional attacks.
- **Soul mechanics** – Collect and use Soul to heal or cast Vengeful Spirit.
- **Healing** – Restore masks using Soul.
- **Custom graphics** – Handled sprites, animations and backgrounds.
- **Particle effects** – Visual effects for combat and other interactions.

## Controls

| Button | Action |
|---|---|
| Arrow keys | Change the direction the Knight is facing. |
| Left / Right | Move the Knight. |
| **ALPHA** | Attack in the direction the Knight is facing. |
| **2ND** | Jump. |
| **MATH** | Cast Vengeful Spirit. |
| **MODE** | Heal using Soul. |

## Screenshots

<!-- Add your gameplay screenshots here -->

<!-- Example: ![Gameplay](screenshots/gameplay.png) -->

## Download

You can find the latest compiled version in the [Releases](../../releases) section.

Download the `.8xp` file and transfer it to your TI-84 Plus CE-T.

You can use [TI Connect CE](https://education.ti.com/en/products/computer-software/ti-connect-ce-sw) to transfer the game to your calculator.

## Building from source

This project was developed using [CEdev](https://ce-programming.github.io/toolchain/).

### Requirements

- [CE C/C++ Toolchain (CEdev)](https://ce-programming.github.io/toolchain/)
- GNU Make (included with CEdev)
- A compatible TI-84 Plus CE/TI-83 Premium CE calculator or emulator

### Compilation

1. Install CEdev by following its [installation guide](https://ce-programming.github.io/toolchain/static/getting-started.html).
2. Clone this repository:

```bash
git clone https://github.com/Finnooo8/Hollow-Knight-on-the-TI-84-Plus-CE-T.git
```

3. Open a CEdev build environment.
4. Navigate to the cloned project directory.
5. Compile the project:

```bash
make
```

The compiled `.8xp` program will be generated in the `bin/` directory.

## Source code

The complete source code and project assets are available in this repository.

Feel free to explore the code, learn from the implementation or experiment with your own modifications.

## Credits and Disclaimer

### Additional Credits

Special thanks to the following artists, whose work served as inspiration for the character sprites used in this project:

- **[RobinEversunshine](https://github.com/RobinEversunshine/Godot_Pixelized_Hollow_Knight)** – Inspiration for the Knight sprite artwork.
- **[Guisante76](https://www.deviantart.com/guisante76/art/Hornet-Sprites-1208252813)** – Inspiration for the Hornet sprite artwork.

Hollow Knight is developed and published by Team Cherry.

This is an unofficial fan-made project. It is not affiliated with, endorsed by or associated with Team Cherry.

All rights to Hollow Knight and its original intellectual property belong to their respective owners.
