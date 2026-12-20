# VGS-X [![CircleCI](https://dl.circleci.com/status-badge/img/gh/suzukiplan/vgsx/tree/master.svg?style=svg)](https://dl.circleci.com/status-badge/redirect/gh/suzukiplan/vgsx/tree/master)

![vgsx.png](./vgsx.png)

## VGS Philosophy

VGS (SUZUKI PLAN - Video Game System) is designed around a single, consistent philosophy:
**to define a stable virtual hardware model and preserve it over time through emulation**.

Rather than treating a game engine as a collection of APIs or libraries,
VGS defines the *computer itself* on which games run — including CPU, graphics, sound, and memory layout.
By fixing this model, games are decoupled from real hardware, operating systems, and evolving toolchains.

The goal of VGS is not technical novelty or maximum performance.
Its value lies in allowing developers to continue creating games
with the same mental model for decades, without being forced to adapt
to external platform changes.

VGS exists to make long-term game creation practical, sustainable,
and intellectually stable.

## Relationship to VGS-Zero

VGS-X is the successor to [VGS-Zero](https://github.com/suzukiplan/vgszero), but it is **not a simple performance upgrade**.
Both systems share the same core philosophy: defining a fixed virtual hardware model and
preserving it long-term through emulation, independent of real hardware and operating systems.

A key design principle common to both VGS-Zero and VGS-X is **real-clock–independent design**.
This principle does not prohibit the use of modern host performance.
Rather, it states that **the semantics and behavior of software must never be defined in terms of
real CPU clocks, host execution speed, or frame timing characteristics**.

In VGS-X, all game logic, timing, and audiovisual behavior are expressed exclusively
within the rules of the virtual hardware—CPU, VDP, sound system, DMA, and memory layout.
Host performance is used only as an implementation resource to faithfully and stably
realize this virtual machine, not as a variable that influences game behavior.

VGS-Zero embodied this idea with an 8-bit Z80-based model, where strong constraints and
complete isolation from host timing allowed games to be treated as artifacts bound to a
timeless machine definition.
VGS-X redefines the same concept around a 32-bit MC68030-based architecture,
greatly expanding computational scale and asset capacity while preserving the same rule:
**software behavior must remain invariant regardless of host performance**.

Rather than competing on raw speed or technological novelty,
VGS-X exists to provide a stable, long-lived virtual game platform.
By clearly separating software semantics from implementation performance,
developers can continue creating games for decades
without changing their fundamental assumptions about time or execution.

## About VGS-X

The VGS-X is a 16-bit game console featuring an MC68030 processor, the YM2612(OPN) FM sound chip, and a proprietary VDP optimized for MC68k architecture.

Basic Features:

- CPU: MC68030 _(unlimited clocks)_
- Fully compatible with the [VGS Standard Library](#vgs-standard-library)
- VDP: VGS-X Video
- [BGM](#0xe010xxo---background-music-bgm): .vgm format (YM2612)
- [SFX](#0xe011xxo---sound-effect-sfx): .wav format (44,100Hz, 16-bits, 2ch)
- High speed [DMA; Direct Memory Access](#0xe00008-0xe00014io---direct-memory-access)
- High speed [i-math (integer math)](#0xe00100-0xe00118io---angle) API
- [Save Data](#0xe030xxio---savedata)

VDP Features:

- Screen Resolution: 320x200 pixels (internally: 640x400)
- Color: 24-bits color (RGB888)
- BG: Four [nametables](#name-table), and Two modes ([Character Pattern and Bitmap](#0xd20028-0xd20034-bitmap-mode))
- BG nametable size: 256x256 (2048x2048 pixels)
- Supported the BG [Hardware Scroll](#0xd20008-0xd20024-hardware-scroll) function
- [Character Pattern](#character-pattern) number: 65,536
- Number of [OAM](#oam-object-attribute-memory) (Sprites): 1,024
- [Size of Sprite](#size-of-sprite): from 8x8 pixels to 512x512 pixels
- Supports [Rotation](#rotate-of-sprite), [Scaling](#scale-of-sprite), [Alpha-blending](#alpha-blend-of-sprite) and [Mask](#mask-of-sprite) for each sprites
- Supports the [Bitmap Graphic Draw](#0xd2004c-0xd20068-bitmap-graphic-draw) functions for [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode)
- Supports the [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) functions for [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode)
- Supports Japanese display for JIS-X-0201 and JIS-X-0208 using k8x12 for [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode)

Games can be developed using the GCC; _GNU Compiler Collection_ for MC68k.

Supported development environment operating systems are **Ubuntu Linux** or **macOS**. _(If you want to use Windows as a development machine, please use WSL2.)_

The runtime environment supports the all of PC operating systems (Windows, macOS, and Linux) that supported by Steam Client.

In the future, we also plan to provide runtimes capable of running on Nintendo Switch 1/2 and PlayStation 4/5. Due to an NDA, we cannot disclose details, but we will be confirmed that the [core](./src) modules can be built and run using the SDKs for those game consoles.

VGS-X aims to provide game developers and publishers with an environment that enables them to deliver games that are fully compatible across any computer with certain performance specifications.

## VGS-X Runtime Philosophy and Portability

VGS-X is provided under the MIT License, which allows free modification,
customization, and redistribution of both the specification and its
reference implementations.

The SDL2-based runtime included in this repository is provided as a
**reference implementation**, intended for development, testing, and
practical use on general-purpose platforms such as PC and Steam.
It is not intended to be the only possible or mandatory runtime.

VGS-X is designed so that developers who require a different execution
environment — including proprietary hardware or console platforms —
can implement their own runtime as needed, based on the published
specification and I/O definitions.

In other words, VGS-X does not attempt to provide “every possible runtime”,
but instead provides a stable virtual hardware specification that makes
such implementations feasible when required.

# First Step Guide

This section describes the **first steps for developing applications for VGS-X**.
It covers setting up the development environment, building and running the Example
(*Hello, World*), creating a new project, and the guidelines necessary to
**maintain compatibility of your game over time**.

By the end of this section, you will be able to build and run a VGS-X application
on your own environment and proceed with game development in a stable and
future-proof manner.

## Setup Build Environment

Since VGS-X can execute MC68030 ELF format modules, you must install `m68k-elf-gcc` to develop games for VGS-X.

On macOS, it can be easily installed via Homebrew. However, since no apt package is provided for Ubuntu Linux, you will need to build it yourself.

### Setup Build Environment: macOS

Please install `m68k-elf-gcc` and `SDL2` in an environment where Xcode and Homebrew are installed.

```bash
brew install m68k-elf-gcc
brew install sdl2
```

### Setup Build Environment: Ubuntu Linux

Below are the installation steps required for game development for the VGS-X.

```bash
# Install Dependencies
sudo apt update
sudo apt install build-essential bison flex libgmp-dev libmpc-dev libmpfr-dev texinfo libncurses5-dev

# Install SDL2 and ALSA
sudo apt install libsdl2-dev libasound2 libasound2-dev

# Make a work directory for build m68k-elf
mkdir ~/m68k-work

# Build and Install the binutils for MC68k
cd ~/m68k-work
wget https://ftp.gnu.org/gnu/binutils/binutils-2.40.tar.gz
tar xvf binutils-2.40.tar.gz
cd binutils-2.40
mkdir ../binutils-build
cd ../binutils-build
../binutils-2.40/configure --target=m68k-elf --prefix=/usr/local/m68k-elf --disable-nls --disable-werror
make -j$(nproc)
sudo make install
export PATH=$PATH:/usr/local/m68k-elf/bin

# Build and Install GCC for MC68k
cd ~/m68k-work
wget https://ftp.gnu.org/gnu/gcc/gcc-12.2.0/gcc-12.2.0.tar.gz
tar xvf gcc-12.2.0.tar.gz
cd gcc-12.2.0
./contrib/download_prerequisites
mkdir ../gcc-build
cd ../gcc-build
../gcc-12.2.0/configure --target=m68k-elf --prefix=/usr/local/m68k-elf --enable-languages=c --disable-nls --disable-libssp --without-headers
make all-gcc -j$(nproc)
make all-target-libgcc -j$(nproc)
sudo make install-gcc install-target-libgcc
```

Add the following line to ~/.zprofile so that the path is set when Terminal launches.

```.zprofile
export PATH=$PATH:/usr/local/m68k-elf/bin
```

> We referenced the following article.
>
> [https://computeralgebra.hatenablog.com/entry/2025/02/26/233231](https://computeralgebra.hatenablog.com/entry/2025/02/26/233231).
>
> We would like to thank the author for writing it!

## Build and Execute an Example

If you've finished installing `m68k-elf-gcc`, you're now ready to start developing games for the VGS-X.

The following steps show how to obtain this repository using `git clone` and then run the example that displays “HELLO, WORLD!”.

```bash
# Move to the home directory.
cd ~

# Clone the VGS-X repository
git clone https://github.com/suzukiplan/vgsx

# Move to the example directory
cd vgsx/example/01_hello

# Build and Execute
make
```

![screen shot](./example/01_hello/screen.png)

## How to Create a New Project

You can create a new project for developing your game by executing the [makeprj](#makeprj) command.

```bash
# Create a new project: "My Game"
~/vgsx/tools/makeprj/makeprj ~/projects/MyGame
```

## Compatibility Policy

VGS-X may introduce changes in future updates that do not preserve backward compatibility (i.e., breaking changes).

As long as you keep the submodule versions that were generated when you ran the [makeprj](#makeprj) command, your project’s compatibility will not be affected. However, if you need features provided by the latest version of VGS-X, review [CHANGES.md](./CHANGES.md) and carefully check the changes in any entries marked **(Disruptive)**.

# Architecture Reference Manual

This section provides a detailed reference to the VGS-X virtual hardware architecture.
It is **not intended to be read linearly from start to finish**.

The contents here are designed to be used **while writing actual game code**—
as a technical reference you can consult whenever you need to understand
memory layout, VDP behavior, I/O semantics, or low-level system details.

If you are new to VGS-X, it is perfectly fine to skip this section at first
and return to it as your implementation progresses.

> All hardware features described in this section can be accessed through the
> **C-language runtime library explained later in the [VGS Standard Library](#vgs-standard-library)**.

## Screen Specification

- It has a fixed screen resolution of **320x200** pixels.
- It has 4 layers of BGs and 1 layer of sprites.
- Each BGs has two modes: [Character Pattern Mode](#character-pattern) and [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode).
- Sprites can display up to 1024.

> _The screen resolution of VGS-X (320x200) is designed to enable full-screen display on the SteamDeck (1280x800)._

## 4k Display

The resolution (coordinate system) of VGS-X is 320×200 pixels, but internally, the screen buffer operates at 640×400 pixels.

Sprites and backgrounds are always rendered at 4× size (twice the width and twice the height).

This design allows sprites to be scaled down to 50% or more without losing pixel detail.

It also reduces pixel loss when rotating sprites.

## Memory Map

In VGS-X, the first 12MB (0x000000 ~ 0xBFFFFF) of the MC68030's 24-bit (16MB) address space is allocated for programs.

The final 1MB (0xF00000 ~ 0xFFFFFF) constitutes the WRAM; _Work RAM area_.

The space between the program and WRAM (0xC00000 ~ 0xEFFFFF = 3MB) constitutes the memory map for the VDP and [I/O](#io-map).

| Address             | Size    | Description  |
|:-------------------:|--------:|:-------------|
| 0x000000 ~ 0xBFFFFF | 12288KB | [Program (ELF module)](#program) |
| 0xC00000 ~ 0xCFFFFF |  1024KB | [Name Table](#name-table) |
| 0xD00000 ~ 0xD0FFFF |    64KB | [OAM](#oam-object-attribute-memory) |
| 0xD10000 ~ 0xD1FFFF |    64KB | [Palette](#palette) |
| 0xD20000 ~ 0xD2FFFF |    64KB | [VDP Register](#vdp-register) |
| 0xD30000 ~ 0xDFFFFF |   832KB | Reserved     |
| 0xE00000 ~ 0xEFFFFF |  1024KB | [I/O](#io-map) |
| 0xF00000 ~ 0xFFFFFF |  1024KB | WRAM         |

When accessing the address range 0xC00000 to 0xEFFFFF used as mmap, access must always be 32-bit aligned.

> Since the least significant two bits are always masked when accessing this address space, accesses to 0xC00000, 0xC00001, 0xC00002, and 0xC00003 always behave as if accessing 0xC00000.

[Character patterns](#character-pattern) and Sound data are stored in Read Only Memory, which cannot be directly referenced from the program. Like VGS-Zero, it is specified by pattern number.

## Program

The program area (0x000000 ~ 0xBFFFFF) contains the [ELF32 _(Executable and Linkable Format 32bit)_](https://refspecs.linuxfoundation.org/elf/gabi4+/ch4.intro.html) binary module.

When tune on the VGS-X, it begins executing the program from the entry point specified in the ELF header of the program loaded from the ROM cartridge.

Note that even if you wish to write your program solely in MC68k assembly language, you must always specify the ELF32 header and Program header that contains valid entry point and executable text.

> However, since there is no advantage to writing high-performance programs in assembly language on the VGS-X, we generally do not recommend writing programs entirely in assembly language.

The following command line the compilation options that must be specified when outputting programs that can run on VGS-X using m68k-elf-gcc.

```
m68k-elf-gcc
    -mc68030                     ... Compile as MC68030 binary
    -O2                          ... Optimize the Runtime Speed
    -I${VGSX_ROOT}/lib           ... Specify the VGS-X API header path using the -I option
    -o program                   
    program.c                    
    -L${VGSX_ROOT}/lib           ... Specify the VGS-X API archive path using the -L option
    -T${VGSX_ROOT}/lib/linker.ld ... Specify the linker.ld file describing the VGS-X memory map using the -T option.
    -Wl,-ecrt0                   ... Specify crt0 as the entry point when using the VGS-X runtime
```

Note that VGS-X does not provide the C standard library, but it does provide the [VGS Standard Library](#vgs-standard-library).

> As an exception, you can use the `stdarg.h` provided by GCC.

## Character Pattern

VGS-X can use 65,536 character patterns.

One character pattern is 8x8 pixels.

The data consists of 32 bytes with the following bit layout:

| px0 | px1 | px2 | px3 | px4 | px5 | px6 | px7 | Line number |
| :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :---------- |
| H00 | L00 | H01 | L01 | H02 | L02 | H03 | L03 | Line 0      |
| H04 | L04 | H05 | L05 | H06 | L06 | H07 | L07 | Line 1      |
| H08 | L08 | H09 | L09 | H10 | L10 | H11 | L11 | Line 2      |
| H12 | L12 | H13 | L13 | H14 | L14 | H15 | L15 | Line 3      |
| H16 | L16 | H17 | L17 | H18 | L18 | H19 | L19 | Line 4      |
| H20 | L20 | H21 | L21 | H22 | L22 | H23 | L23 | Line 5      |
| H24 | L24 | H25 | L25 | H26 | L26 | H27 | L27 | Line 6      |
| H28 | L28 | H29 | L29 | H30 | L30 | H31 | L31 | Line 7      |

- `Hxx` : Upper 4 bits (0 ~ 15 = color number)
- `Lxx` : Lower 4 bits (0 ~ 15 = color number)

Remarks:

- This bit layout is compatible with VGS-Zero.
- Character patterns cannot be referenced directly from the program. You can draw the desired character by specifying the pattern number in the name table or OAM.
- Character pattern number is shared between BGs and Sprites.

> __WIP Note:__ Currently, the character pattern specification assumes that all necessary patterns are loaded at program startup. This means we intend to restrict dynamic pattern rewriting after startup. However, we also believe there is room to consider changing this specification.

## Character Pattern RAM

- At startup (initial state), the chr file specified by [makerom](#makerom) is loaded into memory (Character Pattern RAM).
- Using the [Copy Character Pattern](#0xd20090-0xd20094-copy-character-pattern) feature, you can copy a character from one character pattern number to another.
- Using the [Transfer Character Pattern](#0xd20098-0xd200a0-transfer-character-pattern) feature, you can load character patterns stored in Program ROM or RAM into memory.
- Any memory contents modified by [Copy Character Pattern](#0xd20090-0xd20094-copy-character-pattern) or [Transfer Character Pattern](#0xd20098-0xd200a0-transfer-character-pattern) will be restored to the initial state after a reset.

## Palette

- VGS-X allows up to 1,024 palettes
- Each palette can contain 16 colors in RGB888 format
- Color number 0 is the transparent color
- Color number 0 in Palette number 0 becomes the backdrop (overall background) color.

| Address             | Palette Number | Color Number |
|:-------------------:|:--------------:|:------------:|
| 0xD10000 ~ 0xD10003 |        0       |        0     |
| 0xD10004 ~ 0xD10007 |        0       |        1     |
| 0xD10008 ~ 0xD1000B |        0       |        2     |
|          :          |        :       |        :     |
| 0xD10034 ~ 0xD10037 |        0       |       13     |
| 0xD10038 ~ 0xD1003B |        0       |       14     |
| 0xD1003C ~ 0xD1003F |        0       |       15     |
| 0xD10040 ~ 0xD10043 |        1       |        0     |
| 0xD10044 ~ 0xD10047 |        1       |        1     |
| 0xD10048 ~ 0xD1004B |        1       |        2     |
|          :          |        :       |        :     |
| 0xD103F4 ~ 0xD103F7 |       15       |       13     |
| 0xD103F8 ~ 0xD103FB |       15       |       14     |
| 0xD103FC ~ 0xD103FF |       15       |       15     |
|          :          |        :       |        :     |
| 0xD1FFF4 ~ 0xD1FFF7 |      1023      |       13     |
| 0xD1FFF8 ~ 0xD1FFFB |      1023      |       14     |
| 0xD1FFFC ~ 0xD1FFFF |      1023      |       15     |

Remarks:

- Bit Layout: `******** rrrrrrrr gggggggg bbbbbbbb`
- The palette table uses the full 0xD10000 ~ 0xD1FFFF range (64KB).
- Please note that access to the palette table must always be 4-byte aligned.

## Name Table

- The Name Table is a 256x256 x 4bytes two-dimensional array of the [attributes](#attribute). 
- The visible displayed area is 40x25 in the Name Table (256x256).
- By setting character patterns and attribute data to it, graphics can be displayed on the background layer.
- The Name Table has a four-layer structure, with BG1 displayed on top of BG0, BG2 on top of BG1, and BG3 on top of BG2.

| Address             | Size  | Name Table |
|:-------------------:|:-----:|:----------:|
| 0xC00000 ~ 0xC3FFFF | 256KB |     BG0    |
| 0xC40000 ~ 0xC7FFFF | 256KB |     BG1    |
| 0xC80000 ~ 0xCBFFFF | 256KB |     BG2    |
| 0xCC0000 ~ 0xCFFFFF | 256KB |     BG3    |

In [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode), these areas corresponds to 320x200 pixels.

Please note that access to the name table must always be 4-byte aligned.

## Attribute

The Bit-Layout of the Name Table and OAM's attribute are as follows:

|   Bit   | Mnemonic | Description |
|:-------:|:--------:|:------------|
|  0~15   |   PTN    | [Character Pattern](#character-pattern) Number (0~65535) |
|  16~25  |   PAL    | [Palette](#palette) Number (0~1023) |
|  26~29  | reserved | Specify 0 to maintain future compatibility. |
|   30    |   F/V    | Flip Vertical |
|   31    |   F/H    | Flip Horizontal |

## OAM (Object Attribute Memory)

OAM is a structure with the following attributes.

```c
typedef struct {
    uint32_t visible;     // Visible (0 or not 0)
    int32_t y;            // Position (Y)
    int32_t x;            // Position (X)
    uint32_t attr;        // Attribute
    uint32_t size;        // Size (0: 8x8, 1: 16x16, 2: 24x24, 3: 32x32 ... 63: 512x512)
    int32_t rotate;       // Rotate (-360 ~ 360)
    uint32_t scale;       // Scale (0 ~ 3200 percent)
    uint32_t alpha;       // Alpha (0: disabled, or 0x000001 ~ 0xFFFFFF)
    uint32_t mask;        // Mask (0: disabled, or RGB888)
    uint32_t sly;         // Scale Lock (Y)
    uint32_t slx;         // Scale Lock (X)
    uint32_t pri;         // High Priority Flag
    uint32_t ram_ptr;     // Bitmap Sprite Buffer (RGB888)
    int32_t pivot_x;      // Source pivot (16.16 pixels)
    int32_t pivot_y;      // Source pivot (16.16 pixels)
    uint32_t pivot_enabled; // 1: enable pivot scaling (rotate = 0 only)
} ObjectAttributeMemory;
```

The specifications for each attribute are shown in the table below.

| Name    | Valid Range | Description |
|:--------|:-----------:|:------------|
| visible | 0 or 1      | Display sprite with a non-zero setting. |
| y       | -32768 ~ 32767 | Sprite display coordinates |
| x       | -32768 ~ 32767 | Sprite display coordinates |
| attr    | 32bit          | [Attribute](#attribute) |
| size    | 0 ~ 63         | [Size](#size-of-sprite) |
| rotate  | -360 ~ 360     | [Rotate](#rotate-of-sprite) |
| scale   | 0 ~ 3200       | [Scale](#scale-of-sprite) |
| alpha   | 0 or 0xRRGGBB  | [Alpha Blend](#alpha-blend-of-sprite) |
| mask    | 0 or 0xRRGGBB  | [Mask](#mask-of-sprite) |
| sly     | 0 or 1         | Lock [Scale](#scale-of-sprite) (Y) |
| slx     | 0 or 1         | Lock [Scale](#scale-of-sprite) (X) |
| pri     | 0 or 1         | [High Priority Flag](#high-priority-flag) |
| ram_ptr | 0 or RAM addr  | [Bitmap Sprite](#bitmap-sprite) Buffer (RGB888) |
| pivot_x / pivot_y | signed 16.16 | Source image pivot coordinates, before flipping. |
| pivot_enabled | 0 or 1 | With 1 and `rotate = 0`, `x` and `y` specify the destination pivot in signed 16.16 pixels. |

### (Size of Sprite)

Sprites are displayed as squares measuring `(size + 1) * 8` pixels.

For example, when size is set to 3 (32x32 pixels), the sprite is displayed using `16 = (size + 1) ^ 2` patterns. The layout of the pattern numbers at that time is as follows:

```
Size 3 Pattern Number Layout
+--------+--------+--------+--------+
|        |        |        |        |
| ptn+0  | ptn+1  | ptn+2  | ptn+3  |
|        |        |        |        |
+--------+--------+--------+--------+
|        |        |        |        |
| ptn+4  | ptn+5  | ptn+6  | ptn+7  |
|        |        |        |        |
+--------+--------+--------+--------+
|        |        |        |        |
| ptn+8  | ptn+9  | ptn+10 | ptn+11 |
|        |        |        |        |
+--------+--------+--------+--------+
|        |        |        |        |
| ptn+12 | ptn+13 | ptn+14 | ptn+15 |
|        |        |        |        |
+--------+--------+--------+--------+
```

### (Rotate of Sprite)

By specifying an angle (-360 to 360) for `rotate`, you can draw a rotated sprite.

Note that setting `rotate` to a non-zero value increases the sprite's drawing overhead.

The Sprite rotation feature is useful when combined with the [Angle](#0xe00100-0xe00118io---angle) function.

### (Scale of Sprite)

- You can specify the magnification rate as a percentage on the `scale` within the range of 0 to 3200.
- Setting either `slx` or `sly` to a value other than zero will prevent scaling of either the X or Y axis.

### (Pivot Scaling)

![Pivot scaling: source pivot stays anchored while scaling and flipping](./pivot_scaling.png)

- Pivot scaling samples the image directly around the specified source and destination pivots, preserving fractional coordinates throughout the transformation.
- This avoids zoom jitter caused by rounding the sprite origin.
- Scale locks, flips, alpha and masks also apply.
- `vgs_sprite` clears the pivot fields, selecting the default rendering mode.
- These fields occupy the three formerly reserved words; the OAM layout remains 64 bytes.

### (Alpha Blend of Sprite)

You can specify the alpha blend value for `alpha` in the range of 0x000000 to 0xFFFFFF.

You can assign different alpha values to each RGB component:

- Specifying 0xFF0000 renders only the red component.
- Specifying 0x00FF00 renders only the green component.
- Specifying 0x0000FF renders only the blue component.

### (Mask of Sprite)

Setting a non-zero value (in RGB888 format) to the mask fills the sprite with the specified solid color.

_For example, combining the [Scale](#scale-of-sprite), [Alpha Blend](#alpha-blend-of-sprite), and Mask functions can be used to render the shadows of shoot 'em up aircraft._

### (High Priority Flag)

Setting the high priority flag `pri` allows the drawing priority to be set higher than sprites without `pri` set.

### (Bitmap Sprite)

By setting a RAM address (non-zero) to `ram_ptr` in the Bitmap Sprite Buffer (RGB888), you can display an RGB888-format sprite (1 px = 4 bytes) stored directly in RAM/ROM **without** using a [Character Pattern](#character-pattern).

_* RAM buffer size = `((size + 1) * 8)²`_

## VDP Register

| Address | Name | Mnemonic | Description |
|:-------:|:----:|:--------:|:------------|
|0xD20000 |  R0  | SKIP     | [Skip Screen Update](#0xd20000-skip-screen-update) |
|0xD20004 |  R1  | SPOS     | [Sprites Position](#0xd20004-sprite-position) |
|0xD20008 |  R2  | SX0      | [Scroll X of BG0](#0xd20008-0xd20024-hardware-scroll) |
|0xD2000C |  R3  | SX1      | [Scroll X of BG1](#0xd20008-0xd20024-hardware-scroll) |
|0xD20010 |  R4  | SX2      | [Scroll X of BG2](#0xd20008-0xd20024-hardware-scroll) |
|0xD20014 |  R5  | SX3      | [Scroll X of BG3](#0xd20008-0xd20024-hardware-scroll) |
|0xD20018 |  R6  | SY0      | [Scroll Y of BG0](#0xd20008-0xd20024-hardware-scroll) |
|0xD2001C |  R7  | SY1      | [Scroll Y of BG1](#0xd20008-0xd20024-hardware-scroll) |
|0xD20020 |  R8  | SY2      | [Scroll Y of BG2](#0xd20008-0xd20024-hardware-scroll) |
|0xD20024 |  R9  | SY3      | [Scroll Y of BG3](#0xd20008-0xd20024-hardware-scroll) |
|0xD20028 |  R10 | BMP0     | [Bitmap Mode of BG0](#0xd20028-0xd20034-bitmap-mode) |
|0xD2002C |  R11 | BMP1     | [Bitmap Mode of BG1](#0xd20028-0xd20034-bitmap-mode) |
|0xD20030 |  R12 | BMP2     | [Bitmap Mode of BG2](#0xd20028-0xd20034-bitmap-mode) |
|0xD20034 |  R13 | BMP3     | [Bitmap Mode of BG3](#0xd20028-0xd20034-bitmap-mode) |
|0xD20038 |  R14 | CLSA     | [Clear Screen of All BGs](#0xd20038-0xd20048-clear-screen) |
|0xD2003C |  R15 | CLS0     | [Clear Screen of BG0](#0xd20038-0xd20048-clear-screen) |
|0xD20040 |  R16 | CLS1     | [Clear Screen of BG1](#0xd20038-0xd20048-clear-screen) |
|0xD20044 |  R17 | CLS2     | [Clear Screen of BG2](#0xd20038-0xd20048-clear-screen) |
|0xD20048 |  R18 | CLS3     | [Clear Screen of BG3](#0xd20038-0xd20048-clear-screen) |
|0xD2004C |  R19 | G_BG     | [Bitmap Graphic Draw](#0xd2004c-0xd20068-bitmap-graphic-draw) |
|0xD20050 |  R20 | G_X1     | [Bitmap Graphic Draw](#0xd2004c-0xd20068-bitmap-graphic-draw) |
|0xD20054 |  R21 | G_Y1     | [Bitmap Graphic Draw](#0xd2004c-0xd20068-bitmap-graphic-draw) |
|0xD20058 |  R22 | G_X2     | [Bitmap Graphic Draw](#0xd2004c-0xd20068-bitmap-graphic-draw) |
|0xD2005C |  R23 | G_Y2     | [Bitmap Graphic Draw](#0xd2004c-0xd20068-bitmap-graphic-draw) |
|0xD20060 |  R24 | G_COL    | [Bitmap Graphic Draw](#0xd2004c-0xd20068-bitmap-graphic-draw) |
|0xD20064 |  R25 | G_OPT    | [Bitmap Graphic Draw](#0xd2004c-0xd20068-bitmap-graphic-draw) |
|0xD20068 |  R26 | G_EXE    | [Bitmap Graphic Draw](#0xd2004c-0xd20068-bitmap-graphic-draw) |
|0xD2006C | R27 | SKIP0 | [Skip Rendering BG0](#0xd2006c-0xd20078-skip-rendering-a-specific-bg) |
|0xD20070 | R28 | SKIP1 | [Skip Rendering BG1](#0xd2006c-0xd20078-skip-rendering-a-specific-bg) |
|0xD20074 | R29 | SKIP2 | [Skip Rendering BG2](#0xd2006c-0xd20078-skip-rendering-a-specific-bg) |
|0xD20078 | R30 | SKIP3 | [Skip Rendering BG3](#0xd2006c-0xd20078-skip-rendering-a-specific-bg) |
|0xD2007C | R31 | PF_INIT | Initialize the [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) coodinates. |
|0xD20080 | R32 | PF_PTN | [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) pattern number |
|0xD20084 | R33 | PF_DX | [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) diff-X |
|0xD20088 | R34 | PF_DY | [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) diff-Y |
|0xD2008C | R35 | PF_WIDTH | [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) width |
|0xD20090 | R36 | CP_FR | [Copy Character Pattern (From)](#0xd20090-0xd20094-copy-character-pattern) |
|0xD20094 | R37 | CP_TO | [Copy Character Pattern (To)](#0xd20090-0xd20094-copy-character-pattern) |
|0xD20098 |  R38 | TR_ADDR  | [Transfer Character Pattern (address)](#0xd20098-0xd200a0-transfer-character-pattern) |
|0xD2009C |  R39 | TR_SIZE  | [Transfer Character Pattern (size)](#0xd20098-0xd200a0-transfer-character-pattern) |
|0xD200A0 |  R40 | TR_TO  | [Transfer Character Pattern (pattern)](#0xd20098-0xd200a0-transfer-character-pattern) |
|0xD200A4 | R41 | M7_EN0 | [Mode 7 enable of BG0](#0xd200a4-0xd20130-mode-7) |
|0xD200A8 | R42 | M7_EN1 | [Mode 7 enable of BG1](#0xd200a4-0xd20130-mode-7) |
|0xD200AC | R43 | M7_EN2 | [Mode 7 enable of BG2](#0xd200a4-0xd20130-mode-7) |
|0xD200B0 | R44 | M7_EN3 | [Mode 7 enable of BG3](#0xd200a4-0xd20130-mode-7) |
|0xD200B4 | R45 | M7_A0 | [Mode 7 matrix A of BG0](#0xd200a4-0xd20130-mode-7) |
|0xD200B8 | R46 | M7_A1 | [Mode 7 matrix A of BG1](#0xd200a4-0xd20130-mode-7) |
|0xD200BC | R47 | M7_A2 | [Mode 7 matrix A of BG2](#0xd200a4-0xd20130-mode-7) |
|0xD200C0 | R48 | M7_A3 | [Mode 7 matrix A of BG3](#0xd200a4-0xd20130-mode-7) |
|0xD200C4 | R49 | M7_B0 | [Mode 7 matrix B of BG0](#0xd200a4-0xd20130-mode-7) |
|0xD200C8 | R50 | M7_B1 | [Mode 7 matrix B of BG1](#0xd200a4-0xd20130-mode-7) |
|0xD200CC | R51 | M7_B2 | [Mode 7 matrix B of BG2](#0xd200a4-0xd20130-mode-7) |
|0xD200D0 | R52 | M7_B3 | [Mode 7 matrix B of BG3](#0xd200a4-0xd20130-mode-7) |
|0xD200D4 | R53 | M7_C0 | [Mode 7 matrix C of BG0](#0xd200a4-0xd20130-mode-7) |
|0xD200D8 | R54 | M7_C1 | [Mode 7 matrix C of BG1](#0xd200a4-0xd20130-mode-7) |
|0xD200DC | R55 | M7_C2 | [Mode 7 matrix C of BG2](#0xd200a4-0xd20130-mode-7) |
|0xD200E0 | R56 | M7_C3 | [Mode 7 matrix C of BG3](#0xd200a4-0xd20130-mode-7) |
|0xD200E4 | R57 | M7_D0 | [Mode 7 matrix D of BG0](#0xd200a4-0xd20130-mode-7) |
|0xD200E8 | R58 | M7_D1 | [Mode 7 matrix D of BG1](#0xd200a4-0xd20130-mode-7) |
|0xD200EC | R59 | M7_D2 | [Mode 7 matrix D of BG2](#0xd200a4-0xd20130-mode-7) |
|0xD200F0 | R60 | M7_D3 | [Mode 7 matrix D of BG3](#0xd200a4-0xd20130-mode-7) |
|0xD200F4 | R61 | M7_CX0 | [Mode 7 center X of BG0](#0xd200a4-0xd20130-mode-7) |
|0xD200F8 | R62 | M7_CX1 | [Mode 7 center X of BG1](#0xd200a4-0xd20130-mode-7) |
|0xD200FC | R63 | M7_CX2 | [Mode 7 center X of BG2](#0xd200a4-0xd20130-mode-7) |
|0xD20100 | R64 | M7_CX3 | [Mode 7 center X of BG3](#0xd200a4-0xd20130-mode-7) |
|0xD20104 | R65 | M7_CY0 | [Mode 7 center Y of BG0](#0xd200a4-0xd20130-mode-7) |
|0xD20108 | R66 | M7_CY1 | [Mode 7 center Y of BG1](#0xd200a4-0xd20130-mode-7) |
|0xD2010C | R67 | M7_CY2 | [Mode 7 center Y of BG2](#0xd200a4-0xd20130-mode-7) |
|0xD20110 | R68 | M7_CY3 | [Mode 7 center Y of BG3](#0xd200a4-0xd20130-mode-7) |
|0xD20114 | R69 | M7_TX0 | [Mode 7 translation X of BG0](#0xd200a4-0xd20130-mode-7) |
|0xD20118 | R70 | M7_TX1 | [Mode 7 translation X of BG1](#0xd200a4-0xd20130-mode-7) |
|0xD2011C | R71 | M7_TX2 | [Mode 7 translation X of BG2](#0xd200a4-0xd20130-mode-7) |
|0xD20120 | R72 | M7_TX3 | [Mode 7 translation X of BG3](#0xd200a4-0xd20130-mode-7) |
|0xD20124 | R73 | M7_TY0 | [Mode 7 translation Y of BG0](#0xd200a4-0xd20130-mode-7) |
|0xD20128 | R74 | M7_TY1 | [Mode 7 translation Y of BG1](#0xd200a4-0xd20130-mode-7) |
|0xD2012C | R75 | M7_TY2 | [Mode 7 translation Y of BG2](#0xd200a4-0xd20130-mode-7) |
|0xD20130 | R76 | M7_TY3 | [Mode 7 translation Y of BG3](#0xd200a4-0xd20130-mode-7) |
|0xD20134 | R77 | M7_DEPTH0 | [Mode 7 perspective depth of BG0](#0xd20134-0xd20140-mode-7-perspective-depth) |
|0xD20138 | R78 | M7_DEPTH1 | [Mode 7 perspective depth of BG1](#0xd20134-0xd20140-mode-7-perspective-depth) |
|0xD2013C | R79 | M7_DEPTH2 | [Mode 7 perspective depth of BG2](#0xd20134-0xd20140-mode-7-perspective-depth) |
|0xD20140 | R80 | M7_DEPTH3 | [Mode 7 perspective depth of BG3](#0xd20134-0xd20140-mode-7-perspective-depth) |
|0xD20144 | R81 | M7_FRAC0 | [Mode 7 fractional translation of BG0](#0xd20144-0xd20150-mode-7-fractional-translation) |
|0xD20148 | R82 | M7_FRAC1 | [Mode 7 fractional translation of BG1](#0xd20144-0xd20150-mode-7-fractional-translation) |
|0xD2014C | R83 | M7_FRAC2 | [Mode 7 fractional translation of BG2](#0xd20144-0xd20150-mode-7-fractional-translation) |
|0xD20150 | R84 | M7_FRAC3 | [Mode 7 fractional translation of BG3](#0xd20144-0xd20150-mode-7-fractional-translation) |
|0xD20154 | R85 | M7_FOCAL0 | [Mode 7 focal length of BG0](#0xd20154-0xd20160-mode-7-focal-length) |
|0xD20158 | R86 | M7_FOCAL1 | [Mode 7 focal length of BG1](#0xd20154-0xd20160-mode-7-focal-length) |
|0xD2015C | R87 | M7_FOCAL2 | [Mode 7 focal length of BG2](#0xd20154-0xd20160-mode-7-focal-length) |
|0xD20160 | R88 | M7_FOCAL3 | [Mode 7 focal length of BG3](#0xd20154-0xd20160-mode-7-focal-length) |
|0xD20164 | R89 | M7_BACKDROP0 | [Mode 7 outside-source color of BG0](#0xd20164-0xd20170-mode-7-backdrop) |
|0xD20168 | R90 | M7_BACKDROP1 | [Mode 7 outside-source color of BG1](#0xd20164-0xd20170-mode-7-backdrop) |
|0xD2016C | R91 | M7_BACKDROP2 | [Mode 7 outside-source color of BG2](#0xd20164-0xd20170-mode-7-backdrop) |
|0xD20170 | R92 | M7_BACKDROP3 | [Mode 7 outside-source color of BG3](#0xd20164-0xd20170-mode-7-backdrop) |

Please note that access to the VDP register must always be 4-byte aligned.

### 0xD20000: Skip Screen Update

Setting a value other than zero to this register will skip the screen update every frame (60fps).

### 0xD20004: Sprite Position

Specify the BG layer on which to display the sprite, within the range of 0 to 3.

- 0: Sprites are displayed above BG0 and below BG1 through BG3.
- 1: Sprites are displayed above BG1 and below BG2 through BG3.
- 2: Sprites are displayed above BG2 and below BG3.
- 3: Sprites are displayed above BG3

### 0xD20008-0xD20024: Hardware Scroll

The hardware scroll register behaves differently in Character Pattern Mode and Bitmap Mode.

#### (for Character Pattern Mode)

The VGS-X has a virtual display of 2048x2048 pixels for each BG plane.

For each BG plane, the SX and SY coordinates can be specified within the range 0 to 2047 to define the display origin at the top-left corner.

#### (for Bitmap Mode)

- Writing a positive number to `SX` scrolls the screen **right** by the specified number of pixels.
- Writing a negative number to `SX` scrolls the screen **left** by the specified number of pixels.
- Writing a positive number to `SY` scrolls the screen **down** by the specified number of pixels.
- Writing a negative number to `SY` scrolls the screen **upward** by the specified number of pixels.
- The area after scrolling will be cleared to zero.

### 0xD20028-0xD20034: Bitmap Mode

The VGS-X's display mode defaults to character pattern mode, but can be switched to bitmap mode by setting the BMP register (0xD20028-0xD20034).

- 0: Character Pattern Mode (default)
- 1: Bitmap Mode

When set to Bitmap mode, the name table corresponds to the pixels on the screen (320x200).

Each pixel is set in RGB888 format.

When the pixel color is 0x00000000, it becomes transparent.

### 0xD20038-0xD20048: Clear Screen

You can delete all BGs or specific BGs in bulk.

> Note that when the value to be cleared in bulk is 0, the process is faster compared to non-zero values.

### 0xD2004C-0xD20068: Bitmap Graphic Draw

You can draw various types of shapes to the BG in [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode).

Drawing processing is executed when the execution identifier is written to `G_EXE`.

| `G_BG` | `G_X1` | `G_Y1` | `G_X2` | `G_Y2` | `G_COL` | `G_OPT` | `G_EXE` | Shape |
|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-|
|☑︎|☑︎|☑︎|-|-|☑︎|-| `0` | Pixel <sup>*1</sup> |
|☑︎|☑︎|☑︎|☑︎|☑︎|☑︎|-| `1` | Line |
|☑︎|☑︎|☑︎|☑︎|☑︎|☑︎|-| `2` | Box |
|☑︎|☑︎|☑︎|☑︎|☑︎|☑︎|-| `3` | Box Fill |
|☑︎|☑︎|☑︎|-|-|☑︎|☑︎| `4` | CHR <sup>*2</sup> |
|☑︎|☑︎|☑︎|-|-|☑︎|☑︎| `5` | JIS-X-0201 |
|☑︎|☑︎|☑︎|-|-|☑︎|☑︎| `6` | JIS-X-0208 |
|☑︎|☑︎|☑︎|☑︎|☑︎|-|-| `7` | Clear |
|☑︎|☑︎|☑︎|☑︎|☑︎|-|-| `8` | Window |

Remarks:

1. Reading `G_EXE` allows you to read the color of the pixel drawn at the (`G_X1`, `G_Y1`) position on the background plane specified by `G_BG`.
2. When drawing a character, specify the palette number (0 to 1023) in `G_COL` and the pattern number (0 to 65535) in `G_OPT`. Additionally, setting the most significant bit of `G_COL (0x80000000)` draws the transparent color, while resetting it skips drawing the transparent color.

> Please note that character drawing performance is not as good as in [Character Pattern Mode](#0xd20028-0xd20034-bitmap-mode).

### 0xD2006C-0xD20078: Skip Rendering a Specific BG

Skip displaying a specified BG plane.

This function only skips displaying information on the screen. Information that has already been drawn remains stored in VRAM, so you can read the pixel color using `vgs_read_pixel`.

For example, we envision using this by skipping the rendering of specific background planes designated as “collision detection surfaces,” enabling collision detection via `vgs_read_pixel`.

### 0xD2007C-0xD2008C: Proportional Font

- Setting the starting character pattern number to `0xD2007C (PF_INIT)` initializes the coordinate information for proportional fonts.
- At `PF_INIT`, `PF_DX` and `PF_WIDTH` are initialized appropriately, but `PF_DY` is set to a fixed value determined by the character code.
  - `'_'`, `'.'`, `','`, `'g'` and `'j'` are `PF_DY = 1`
  - `'p'`, `'q'` and `'y'` are `PF_DY = 2`
  - Others are `PF_DY = 0`
- Set the ASCII code (0x00 to 0x7F) of the proportional font to be loaded or updated to `0xD20080 (PF_PTN)`.
- `0xD20084 (PF_DX)`: Read or Update a X-coodinate difference of `PF_PTN`
- `0xD20088 (PF_DY)`: Read or Update a Y-coodinate difference of `PF_PTN`
- `0xD2008C (PF_WIDTH)`: Read or Update a width of `PF_PTN`

See the example of usage: [./example/05_pro-font/program.c](./example/05_pro-font/program.c)

![usage](./example/05_pro-font/screen.png)

### 0xD20090-0xD20094: Copy Character Pattern

Copies data from a specified pattern number to another specified pattern number.

1. Set the source pattern number in `CP_FR` (0xD20090).
2. Specify the destination pattern number in `CP_TO` (0xD20094).

Remarks:

- The copy completes immediately when `CP_TO` is written.

### 0xD20098-0xD200A0: Transfer Character Pattern

Transfers data from a specified memory address to a specified pattern number.

1. Set the source memory address in `TR_ADDR` (0xD20098).
2. Specify the transfer size (in bytes) in `TR_SIZE` (0xD2009C).
3. Transfer to the pattern number specified by `TR_TO` (0xD200A0).

Remarks:

- The memory address specified in `TR_ADDR` must contain raw character pattern data in the [Character Pattern Table](#character-pattern) format.
- `TR_SIZE` must be a multiple of 32.
- The transfer completes immediately when `TR_TO` is written.

### 0xD200A4-0xD20130: Mode 7

R0-R40 retain their existing addresses and behavior. R41-R76 configure the affine transform; R77-R80 add optional perspective depth. R81-R84 retain fractional source translations. R85-R88 control perspective focal length. R89-R92 select the outside-source color. R93-R255 remain reserved.

Mode 7 applies an affine transformation (rotation, scaling, skew, reflection, and translation) independently to each of BG0 through BG3. All four BGs can use different transformations in the same frame. It is an additional rendering option for both Character Pattern Mode and Bitmap Mode, selected by the existing `BMPn` register.

The matrix-based scaling approach is inspired by [SNES Mode 7](https://wiki.superfamicom.org/mode-7-scaling). VGS-X Mode 7 uses the existing VRAM formats and layer composition. Samples outside the source BG are transparent by default; `M7_BACKDROPn` can fill them with a specified color. There is no wrapping or repeated tile.

![mode7.png](mode7.png)

#### Register layout and values

For BG index `n` (0-3), each address below is the BG0 address plus `4 * n`. All accesses are aligned 32-bit reads/writes. These are persistent settings, not drawing commands; reads return the stored value as described below.

| BG0 address | Registers | Format / meaning | Reset value |
|:-----------:|:----------|:-----------------|:-----------:|
| 0xD200A4 | M7_EN0-M7_EN3 | Bit 0: 0 = disabled, 1 = enabled; bits 31-1 ignored on write and read as zero | 0 |
| 0xD200B4 | M7_A0-M7_A3 | Signed 8.8 matrix coefficient A in bits 15-0 | 0x00000100 (+1.0) |
| 0xD200C4 | M7_B0-M7_B3 | Signed 8.8 matrix coefficient B in bits 15-0 | 0 |
| 0xD200D4 | M7_C0-M7_C3 | Signed 8.8 matrix coefficient C in bits 15-0 | 0 |
| 0xD200E4 | M7_D0-M7_D3 | Signed 8.8 matrix coefficient D in bits 15-0 | 0x00000100 (+1.0) |
| 0xD200F4 | M7_CX0-M7_CX3 | Signed 32-bit integer center X, in pixels | 0 |
| 0xD20104 | M7_CY0-M7_CY3 | Signed 32-bit integer center Y, in pixels | 0 |
| 0xD20114 | M7_TX0-M7_TX3 | Signed 32-bit integer source translation X, in pixels | 0 |
| 0xD20124 | M7_TY0-M7_TY3 | Signed 32-bit integer source translation Y, in pixels | 0 |

For matrix registers, bits 31-16 are ignored on write and read as zero. Interpret bits 15-0 as a two's-complement signed 16-bit integer and divide by 256: the range is -128 to 127.99609375, with a step of 1/256. For example, +0.5 is `0x00000080`, +1.0 is `0x00000100`, and -1.0 is `0x0000FF00`. This retains SNES-style coefficient precision while fitting the VGS-X 32-bit register interface. Center and translation registers use all 32 bits in two's-complement representation, without masking or clamping.

Disabling Mode 7 preserves its parameters. Reset disables it on all four BGs and restores the identity matrix and zero centers/translations. Write parameters before enabling the BG, and finish updates before the next [V-SYNC](#0xe00000in---v-sync). Rendering uses one snapshot of the settings for the whole frame at V-SYNC; Mode 7 does not include per-scanline registers or HDMA. Optional perspective is controlled by [M7_DEPTH](#0xd20134-0xd20140-mode-7-perspective-depth).

#### Coordinate transformation

Coordinates use the logical 320x200 screen, with (0, 0) at the top left, X increasing rightward and Y increasing downward. Mode 7 is evaluated before the existing 2x display enlargement. Each integer destination coordinate `(x, y)` is mapped back to a source BG pixel; no half-pixel offset is added.

Let `fx` and `fy` be the unsigned fractional bytes from [M7_FRAC](#0xd20144-0xd20150-mode-7-fractional-translation), both zero after reset. Let `a`, `b`, `c`, and `d` be the signed integer values in the low 16 bits of `M7_A` through `M7_D` (before division by 256). Let `cx`, `cy`, `tx`, and `ty` be the corresponding center and translation values for this BG.

```text
Character Pattern Mode: scroll_x = SXn & 2047, scroll_y = SYn & 2047
Bitmap Mode:            scroll_x = 0,          scroll_y = 0

u = x - cx
v = y - cy
source_x = floor((a * u + b * v + fx) / 256) + cx + tx + scroll_x
source_y = floor((c * u + d * v + fy) / 256) + cy + ty + scroll_y
```

Use signed 64-bit intermediate arithmetic, including coordinate subtraction and final additions; do not allow 32-bit overflow. Sum both products before rounding. `floor` rounds toward negative infinity (for example, -1/256 becomes -1), not toward zero. Sample only the resulting integer pixel, with no interpolation or antialiasing.

The matrix maps destination coordinates to source coordinates, so a coefficient of 0.5 produces a displayed enlargement of 2x. The center specifies the common pivot in screen and source coordinates before source translation and scroll are added. Positive `tx`/`ty` move the sampled region toward larger source coordinates; with the identity matrix, the image moves left/up. To position source point `(px, py)` at screen center `(cx, cy)`, set `tx = px - cx - scroll_x` and `ty = py - cy - scroll_y`.

The formula is defined even for a singular matrix: all-zero coefficients sample the single point `(cx + tx + scroll_x, cy + ty + scroll_y)` for every destination pixel. Zero coefficients do not implicitly disable or hide the BG.

#### Source bounds and composition

| Source mode | Valid source coordinates | Sampling and transparency |
|:------------|:-------------------------|:--------------------------|
| Character Pattern | `0 <= source_x < 2048`, `0 <= source_y < 2048` | Select the existing 8x8 tile and pixel from the 256x256 name table; apply that tile's H/V flip and palette attributes. Color index 0 remains transparent. |
| Bitmap | `0 <= source_x < 320`, `0 <= source_y < 200` | Read the existing RGB888 pixel from the name table. Pixel value `0x00000000` remains transparent. |

Here, “outside” means outside the full source BG bounds, not outside the visible 320x200 viewport. Check the calculated coordinates against these bounds before accessing VRAM; never mask or wrap the calculated source coordinates. With `M7_BACKDROPn = 0`, an out-of-bounds sample leaves the already composed pixel unchanged, exposing lower BGs or sprites (or the normal frame background if no layer has drawn there).

Mode 7 changes only how a BG is sampled for display. BG ordering, `SPOS`, `SKIP`, and `SKIP0`-`SKIP3` retain their behavior. Bitmap drawing, clearing, transfers, and pixel reads continue to operate on untransformed VRAM. The Bitmap Mode Window remains a destination-screen clipping rectangle and is not transformed.

In Character Pattern Mode, the existing scroll origin is added after the matrix transformation, as shown above. With the identity matrix and zero translation, the result matches ordinary scrolling wherever the source coordinate is in bounds; crossing an edge uses `M7_BACKDROPn` (transparent by default) instead of wrapping. In Bitmap Mode, writing `SXn`/`SYn` retains its existing immediate VRAM scroll-and-clear behavior, so the stored values are not added again during Mode 7 rendering. Use `M7_TXn`/`M7_TYn` for translation without modifying bitmap data.

When `M7_ENn` is zero, all Mode 7 parameters are ignored and the existing rendering path, including Character Pattern Mode wrapping, is used.

#### Example settings

The following values apply to one BG. Set `M7_ENn = 1`, `M7_CXn = 160`, `M7_CYn = 100`, and `M7_TXn = M7_TYn = 0`. For Character Pattern Mode, also set `SXn = SYn = 0`. Coefficients below are 32-bit register values.

| Displayed effect around (160, 100) | M7_An | M7_Bn | M7_Cn | M7_Dn |
|:----------------------------------|:-----:|:-----:|:-----:|:-----:|
| Identity | 0x00000100 | 0 | 0 | 0x00000100 |
| 2x enlargement | 0x00000080 | 0 | 0 | 0x00000080 |
| Half-size | 0x00000200 | 0 | 0 | 0x00000200 |
| 90 degrees clockwise | 0 | 0x00000100 | 0x0000FF00 | 0 |
| Horizontal skew: displayed X offset = 0.5 * (Y - 100) | 0x00000100 | 0x0000FF80 | 0 | 0x00000100 |

For an arbitrary clockwise displayed rotation `theta` and positive uniform display scale `s`, set `A = cos(theta)/s`, `B = sin(theta)/s`, `C = -sin(theta)/s`, and `D = cos(theta)/s`, quantized to signed 8.8. Values must fit the coefficient range. A single affine matrix provides a constant skew across the BG; use [M7_DEPTH](#0xd20134-0xd20140-mode-7-perspective-depth) to add perspective with scale varying by scanline.

#### Validation criteria

- Enable different transforms on all four BGs simultaneously, including a mixture of Character Pattern and Bitmap sources; verify layer order and sprite insertion.
- Verify identity, enlargement, reduction, rotation, skew, negative coefficients, and a singular matrix against the coordinate formula.
- Verify source coordinates -1, 0, width/height - 1, and width/height, including fractional negative results; outside samples must expose lower layers without wrapping when the backdrop is zero.
- Verify tile flips, palettes, transparent pixels, bitmap destination clipping, and both modes' scroll behavior.
- Verify register readback, ignored bits, reset defaults, disable/re-enable, frame snapshot timing, and extreme signed center/translation values without arithmetic overflow or out-of-bounds reads.

### 0xD20134-0xD20140: Mode 7 Perspective Depth

`M7_DEPTHn` adds a perspective projection to BG `n` after its affine transform. Each register is an aligned 32-bit unsigned angle in degrees, clamped to 0..75 on write; reads return the clamped value. Reset sets all four values to zero. Zero preserves the original affine rendering exactly. The value is ignored while `M7_ENn` is disabled.

The logical 320x200 viewport defines the reference plane for projection. Rendering extends horizontally beyond that reference plane to fill the display width wherever the transformed source BG is in bounds. Increasing the angle makes the far (top) edge narrower than the near (bottom) edge and foreshortens its height. The near edge fits the display width and lies on logical row 199. Any vertical margin is therefore above the plane and remains transparent. The projected reference rectangle is trapezoidal, but its sloped sides do not clip map rendering. The existing source-BG bounds, transparency, tile attributes, layer ordering, and bitmap destination clipping still apply.

The projection uses focal length `F = M7_FOCALn`, initially 200 logical pixels. Let `s = vgsx_sin[depth] / 256` and `c = vgsx_cos[depth] / 256`, using VGS-X's integer-degree trigonometric tables. For affine viewport coordinates `(X, Y)`:

```text
v = Y - 100
near_den = 1 - 99 * s / F
near_y = 99 * c / near_den
screen_x = 160 + (X - 160) * near_den / (1 - v * s / F)
screen_y = 199 - near_y + v * c / (1 - v * s / F)
```

For rendering, invert this projection at each destination `(x, y)` before applying the original Mode 7 matrix:

```text
r = y - 199 + near_y
denom = c + r * s / F
v = r / denom
Y = 100 + v
X = 160 + (x - 160) * (1 - v * s / F) / near_den
```

Reject `denom <= 0`, `Y < 0`, or `Y >= 200` as transparent. Do not clip `X` to 0..319: continue the inverse projection across the entire destination width, then check the final source coordinates against the source BG bounds. On row 199, use `v = 99` exactly to keep the near edge aligned. Substitute the unrounded `(X, Y)` for `(x, y)` in the affine source-coordinate formula; floor only the final source coordinates. The inverse projection is evaluated in double precision. Perspective acts before sampling and does not resample an intermediate framebuffer.

The affine center `(M7_CXn, M7_CYn)` is specified in the **unprojected** viewport. Its projected screen position is fixed while scrolling or rotating. To center a tracked point within the visible plane, choose `CX = 160` and the nearest integer to `CY = 100 + (19800 * S - F * 256) / (F * 512 + S)`, where `S = vgsx_sin[depth]`. This maps it to the midpoint between the projected top and bottom edges. Translate the source point to that center using `M7_TXn`/`M7_TYn` as usual.

### 0xD20144-0xD20150: Mode 7 Fractional Translation

`M7_FRACn` supplies the fractional parts of the source translation for BG `n`. Bits 7-0 contain X and bits 15-8 contain Y; each is an unsigned value in 0..255 representing 0..255/256 pixels. Bits 31-16 are ignored on write and read as zero. Access is aligned 32-bit. Reset clears all four registers, preserving the previous integer-translation behavior.

Add these fractions **before** the final source-coordinate floor, in both affine and perspective rendering. They are ignored while Mode 7 is disabled and do not modify VRAM. Existing signed integer `M7_TXn`/`M7_TYn` values retain their meaning. Negative translations use a floored integer part and a positive fraction: -0.5px is `TX = -1` and X fraction 128.

For a positive Q8.8 tracked coordinate, write its integer part minus the camera center to `TX`/`TY`, and pack its low eight bits into `M7_FRAC`. Finish all writes before V-SYNC. This avoids independent integer rounding of X and Y, which can make diagonal camera movement wobble sideways. Pixels are still sampled without filtering; the extension retains subpixel positioning rather than blending colors.

### 0xD20154-0xD20160: Mode 7 Focal Length

`M7_FOCALn` controls the focal length of BG `n` in logical pixels. It is an aligned 32-bit unsigned register, clamped to 100..4096 on write; reads return the clamped value. Reset sets each register to 200, preserving the original perspective behavior. It is ignored when `M7_DEPTHn` is zero or Mode 7 is disabled.

A shorter focal length increases the difference in scale between nearby and distant ground. The near edge stays fixed at row 199 and fits the screen width. A longer focal length approaches orthographic projection. Use the same `F` when computing the projected camera anchor. The lower limit keeps the projection denominator positive throughout the reference plane for every supported depth angle.

### 0xD20164-0xD20170: Mode 7 Backdrop

`M7_BACKDROP0` through `M7_BACKDROP3` specify the RGB888 color used when a transformed sample falls outside that BG's original source rectangle (2048x2048 for character mode, 320x200 for bitmap mode). These aligned 32-bit registers use bits 23-0; upper bits are ignored on write and read as zero. Reset sets all four to zero, preserving transparency. A nonzero value fills these pixels at the BG's normal layer position, including margins produced by rotation, scaling, translation, or perspective sampling.

Transparent pixels inside the source remain transparent. Perspective's upper margin outside the projected ground stays transparent, so a separate sky can occupy it. Bitmap destination windows and BG skipping still apply. The setting is ignored when Mode 7 is disabled.

## I/O Map

I/O instructions in VGS-X can be executed by performing input/output operations on the memory area from 0xE00000 to 0xEFFFFF.

Note that all addresses and values for I/O instructions must be specified as 32-bit values.

In means a read by the program; Out means a write. `o` indicates a supported operation; `-` indicates an unsupported operation.

| Address  | In  | Out | Description |
|:--------:|:---:|:---:|:------------|
| 0xE00000 |  o  |  -  | [V-SYNC](#0xe00000in---v-sync) |
| 0xE00000 |  -  |  o  | [Console Output](#0xe00000out---console-output) |
| 0xE00004 |  o  |  o  | [Random](#0xe00004io---random) |
| 0xE00008 |  -  |  o  | [DMA: Source](#0xe00008-0xe00014io---direct-memory-access) |
| 0xE0000C |  -  |  o  | [DMA: Destination](#0xe00008-0xe00014io---direct-memory-access) |
| 0xE00010 |  -  |  o  | [DMA: Argument](#0xe00008-0xe00014io---direct-memory-access) |
| 0xE00014 |  o  |  o  | [DMA: Execute](#0xe00008-0xe00014io---direct-memory-access) |
| 0xE00018 |  o  |  -  | [Current Random Seed](#0xe00004io---random) |
| 0xE00100 |  -  |  o  | [Angle: X1](#0xe00100-0xe00118io---angle) |
| 0xE00104 |  -  |  o  | [Angle: Y1](#0xe00100-0xe00118io---angle) |
| 0xE00108 |  -  |  o  | [Angle: X2](#0xe00100-0xe00118io---angle) |
| 0xE0010C |  -  |  o  | [Angle: Y2](#0xe00100-0xe00118io---angle) |
| 0xE00110 |  o  |  o  | [Angle: Get/Set Degree (0 to 359)](#0xe00100-0xe00118io---angle) |
| 0xE00114 |  o  |  -  | [Angle: Get int-sin (-256 to 256)](#0xe00100-0xe00118io---angle) |
| 0xE00118 |  o  |  -  | [Angle: Get int-cos (-256 to 256)](#0xe00100-0xe00118io---angle) |
| 0xE01000 |  -  |  o  | [Play BGM](#0xe010xxo---background-music-bgm) |
| 0xE01004 |  -  |  o  | [BGM Playback Options](#0xe010xxo---background-music-bgm) |
| 0xE01008 |  o  |  o  | Set/Get the [BGM Master Volume](#0xe010xxo---background-music-bgm) |
| 0xE0100C |  o  |  -  | [BGM position in 44,100Hz samples](#0xe010xxo---background-music-bgm) |
| 0xE01100 |  -  |  o  | [Play SFX](#0xe011xxo---sound-effect-sfx) |
| 0xE01104 |  -  |  o  | [Stop SFX](#0xe011xxo---sound-effect-sfx) |
| 0xE01108 |  o  |  o  | Set/Get the [SFX Master Volume](#0xe011xxo---sound-effect-sfx) |
| 0xE02000 |  o  |  -  | [Gamepad: D-pad - Up](#0xe020xxi---gamepad) |
| 0xE02004 |  o  |  -  | [Gamepad: D-pad - Down](#0xe020xxi---gamepad) |
| 0xE02008 |  o  |  -  | [Gamepad: D-pad - Left](#0xe020xxi---gamepad) |
| 0xE0200C |  o  |  -  | [Gamepad: D-pad - Right](#0xe020xxi---gamepad) |
| 0xE02010 |  o  |  -  | [Gamepad: A button](#0xe020xxi---gamepad) |
| 0xE02014 |  o  |  -  | [Gamepad: B button](#0xe020xxi---gamepad) |
| 0xE02018 |  o  |  -  | [Gamepad: X button](#0xe020xxi---gamepad) |
| 0xE0201C |  o  |  -  | [Gamepad: Y button](#0xe020xxi---gamepad) |
| 0xE02020 |  o  |  -  | [Gamepad: Start button](#0xe020xxi---gamepad) |
| 0xE02100 |  o  |  o  | [Gamepad: Type](#0xe021xxio---gamepad-types) |
| 0xE02104 |  o  |  -  | [Gamepad: Get Button ID of A button](#0xe021xxio---gamepad-types) |
| 0xE02108 |  o  |  -  | [Gamepad: Get Button ID of B button](#0xe021xxio---gamepad-types) |
| 0xE0210C |  o  |  -  | [Gamepad: Get Button ID of X button](#0xe021xxio---gamepad-types) |
| 0xE02110 |  o  |  -  | [Gamepad: Get Button ID of Y button](#0xe021xxio---gamepad-types) |
| 0xE02114 |  o  |  -  | [Gamepad: Get Button ID of Start button](#0xe021xxio---gamepad-types) |
| 0xE02118 |  -  |  o  | [Gamepad: Get Button Name String (Button ID)](#0xe021xxio---gamepad-types) |
| 0xE0211C |  -  |  o  | [Gamepad: Get Button Name String (RAM address)](#0xe021xxio---gamepad-types) |
| 0xE02200 |  o  |  o  | [PC keyboard mode](#pc-keyboard) |
| 0xE02204 |  o  |  o  | [PC keyboard snapshot](#pc-keyboard) |
| 0xE02300 |  o  |  -  | [MIDI connection status](#midi-input) |
| 0xE02304 |  o  |  o  | [Read MIDI event / clear queue](#midi-input) |
| 0xE03000 |  -  |  o  | [SaveData: Address](#0xe030xxio---savedata) |
| 0xE03004 |  o  |  o  | [SaveData: Execute Save(out) or Load(in)](#0xe030xxio---savedata) |
| 0xE03008 |  o  |  -  | [SaveData: Check Size](#0xe030xxio---savedata) |
| 0xE0300C |  -  |  o  | [SaveData: Implicit Save](#0xe030xxio---savedata) |
| 0xE03010 |  -  |  o  | [SaveData: Load Request Size](#0xe030xxio---savedata) |
| 0xE03100 |  -  |  o  | [Sequencial: Open for Write](#0xe031xxio---large-sequencial-file-io) |
| 0xE03104 |  -  |  o  | [Sequencial: Write a Byte](#0xe031xxio---large-sequencial-file-io) |
| 0xE03108 |  -  |  o  | [Sequencial: Commit](#0xe031xxio---large-sequencial-file-io) |
| 0xE03110 |  -  |  o  | [Sequencial: Open for Read](#0xe031xxio---large-sequencial-file-io) |
| 0xE03114 |  o  |  -  | [Sequencial: Read a Byte](#0xe031xxio---large-sequencial-file-io) |
| 0xE04000 |  o  |  -  | [UTC: Year](#0xe040xxin---calendar)|
| 0xE04004 |  o  |  -  | [UTC: Month](#0xe040xxin---calendar)|
| 0xE04008 |  o  |  -  | [UTC: Day of Month](#0xe040xxin---calendar)|
| 0xE0400C |  o  |  -  | [UTC: Hour](#0xe040xxin---calendar)|
| 0xE04010 |  o  |  -  | [UTC: Minute](#0xe040xxin---calendar)|
| 0xE04014 |  o  |  -  | [UTC: Second](#0xe040xxin---calendar)|
| 0xE04020 |  o  |  -  | [Local: Year](#0xe040xxin---calendar)|
| 0xE04024 |  o  |  -  | [Local: Month](#0xe040xxin---calendar)|
| 0xE04028 |  o  |  -  | [Local: Day of Month](#0xe040xxin---calendar)|
| 0xE0402C |  o  |  -  | [Local: Hour](#0xe040xxin---calendar)|
| 0xE04030 |  o  |  -  | [Local: Minute](#0xe040xxin---calendar)|
| 0xE04034 |  o  |  -  | [Local: Second](#0xe040xxin---calendar)|
| 0xE05000 |  o  |  -  | [Mouse: Enabled](#0xe050xxio---mouse) |
| 0xE05004 |  o  |  o  | [Mouse: Hidden](#0xe050xxio---mouse) |
| 0xE05008 |  o  |  -  | [Mouse: Moving](#0xe050xxio---mouse) |
| 0xE0500C |  o  |  -  | [Mouse: X](#0xe050xxio---mouse) |
| 0xE05010 |  o  |  -  | [Mouse: Y](#0xe050xxio---mouse) |
| 0xE05014 |  o  |  o  | [Mouse: Cursor Pattern](#0xe050xxio---mouse) |
| 0xE05018 |  o  |  o  | [Mouse: Cursor Palette](#0xe050xxio---mouse) |
| 0xE0501C |  o  |  -  | [Mouse: Scroll (Vertical)](#0xe050xxio---mouse) |
| 0xE05020 |  o  |  -  | [Mouse: Scroll (Horizontal)](#0xe050xxio---mouse) |
| 0xE05100 |  o  |  -  | [Mouse: Left Button](#0xe050xxio---mouse) |
| 0xE05104 |  o  |  -  | [Mouse: Left Click](#0xe050xxio---mouse) |
| 0xE05108 |  o  |  -  | [Mouse: Left Click X](#0xe050xxio---mouse) |
| 0xE0510C |  o  |  -  | [Mouse: Left Click Y](#0xe050xxio---mouse) |
| 0xE05200 |  o  |  -  | [Mouse: Right Button](#0xe050xxio---mouse) |
| 0xE05204 |  o  |  -  | [Mouse: Right Click](#0xe050xxio---mouse) |
| 0xE05208 |  o  |  -  | [Mouse: Right Click X](#0xe050xxio---mouse) |
| 0xE0520C |  o  |  -  | [Mouse: Right Click Y](#0xe050xxio---mouse) |
| 0xE06000 |  o  |  -  | [YM2612: Channel 0 Frequency](#0xe06xxx---ym2612) |
| 0xE06004 |  o  |  -  | [YM2612: Channel 1 Frequency](#0xe06xxx---ym2612) |
| 0xE06008 |  o  |  -  | [YM2612: Channel 2 Frequency](#0xe06xxx---ym2612) |
| 0xE0600C |  o  |  -  | [YM2612: Channel 3 Frequency](#0xe06xxx---ym2612) |
| 0xE06010 |  o  |  -  | [YM2612: Channel 4 Frequency](#0xe06xxx---ym2612) |
| 0xE06014 |  o  |  -  | [YM2612: Channel 5 Frequency](#0xe06xxx---ym2612) |
| 0xE06100 |  o  |  -  | [YM2612: Channel 0 Volume](#0xe06xxx---ym2612) |
| 0xE06104 |  o  |  -  | [YM2612: Channel 1 Volume](#0xe06xxx---ym2612) |
| 0xE06108 |  o  |  -  | [YM2612: Channel 2 Volume](#0xe06xxx---ym2612) |
| 0xE0610C |  o  |  -  | [YM2612: Channel 3 Volume](#0xe06xxx---ym2612) |
| 0xE06110 |  o  |  -  | [YM2612: Channel 4 Volume](#0xe06xxx---ym2612) |
| 0xE06114 |  o  |  -  | [YM2612: Channel 5 Volume](#0xe06xxx---ym2612) |
| 0xE06200 |  o  |  o  | [YM2612: Channel 0 Mute](#0xe06xxx---ym2612) |
| 0xE06204 |  o  |  o  | [YM2612: Channel 1 Mute](#0xe06xxx---ym2612) |
| 0xE06208 |  o  |  o  | [YM2612: Channel 2 Mute](#0xe06xxx---ym2612) |
| 0xE0620C |  o  |  o  | [YM2612: Channel 3 Mute](#0xe06xxx---ym2612) |
| 0xE06210 |  o  |  o  | [YM2612: Channel 4 Mute](#0xe06xxx---ym2612) |
| 0xE06214 |  o  |  o  | [YM2612: Channel 5 Mute](#0xe06xxx---ym2612) |
| 0xE06300 |  -  |  o  | [YM2612: Register write](#0xe06xxx---ym2612) |
| 0xE07000 |  o  |  -  | [Debug Switch](#0xe070xx---debug-switch) |
| 0xE07004 |  o  |  -  | [Debug Switch](#0xe070xx---debug-switch) |
| 0xE07008 |  o  |  -  | [Debug Switch](#0xe070xx---debug-switch) |
| 0xE0700C |  o  |  -  | [Debug Switch](#0xe070xx---debug-switch) |
| 0xE07010 |  o  |  -  | [Debug Switch](#0xe070xx---debug-switch) |
| 0xE07014 |  o  |  -  | [Debug Switch](#0xe070xx---debug-switch) |
| 0xE07018 |  o  |  -  | [Debug Switch](#0xe070xx---debug-switch) |
| 0xE0701C |  o  |  -  | [Debug Switch](#0xe070xx---debug-switch) |
| 0xE07020 |  o  |  -  | [Debug Switch](#0xe070xx---debug-switch) |
| 0xE07024 |  o  |  -  | [Debug Switch](#0xe070xx---debug-switch) |
| 0xE7FFF4 |  -  |  o  | [Abort](#0xe7fff4out---abort) |
| 0xE7FFF8 |  -  |  o  | [Reset](#0xe7fff8out---reset) |
| 0xE7FFFC |  -  |  o  | [Exit](#0xe7fffcout---exit) |
| 0xE80000 ~ 0xE8FFFC | o | o | [User-Defined I/O](#0xe8xxxxio---user-defined-io) |

### 0xE00000[in] - V-SYNC

VGS-Zero employed the typical drawing method of the CRT era, namely drawing line by line. However, VGS-X differs significantly from this approach.

When an MC68k program inputs V-SYNC (0xE00000), VGS-X references the VRAM at that point to draw BG0 through BG3 and sprites. It then synchronizes at 60fps before returning a response to the MC68k.

```c
// Execute the process to update the VRAM
drawProc();

// Waiting for vertical sync (Internally executes the InPort at 0xE00000)
vgs_vsync();

// Below processing will be executed after synchronization is complete.
afterDrawProc();
```

The `vgs_vsync` function is defined in [vgs.h](./lib/vgs.h).

> __Design Philosophy:__ By adopting this specification, the VGS-X MC68k eliminates the concept of operating clock frequency. VGS-X can execute MC68k code up to the host computer's maximum performance. You (Game Developers) themselves must describe the minimum spec required to run your game to your customers.

### 0xE00000[out] - Console Output

Writing a value to 0xE00000 allows you to output characters to the console.

This feature is intended for use in game log output and similar applications.

```c
vgs_print("Hello, World!\n");
```

The `vgs_print` function is defined in [log.h](./lib/log.h).

### 0xE00004[i/o] - Random

- Writing `VGS_IO_RANDOM` (0xE00004) sets the current random seed to the lower 16 bits of the value.
- Reading `VGS_IO_RANDOM` returns the random number (0 to 65535) corresponding to the current seed, then increments the seed modulo 65,536.
- Reading `VGS_IN_RANDOM_SEED` (0xE00018) returns the current seed without changing it.
- The random number generation in VGS-X is deterministic and repeats every 65,536 reads for the same seed.

### 0xE00008-0xE00014[i/o] - Direct Memory Access

| `Destination` | `Source` | `Argument` | `Execute` | Description |
|:-:|:-:|:-:|:-:|:-|
|-|☑︎|`target`| `in` | [Search](#dma-search) |
|☑︎|☑︎|`size`| `out(0)` | [Copy](#dma-copy) |
|☑︎|☑︎|`size`| `out(1)` | [Set](#dma-set) |
|☑︎|☑︎|-| `out(2)` | [UTF8 to SJIS](#dma-utf8-to-sjis-string) |

#### DMA Search

Search for the byte data specified by the lower 8 bits of `Argument` (target) starting from the address specified by `Source`.

Remarks:

- The upper 24 bits of `Argument` are ignored.
- The `Source` must be either a Program Address (0x000000 to Size-of-Program) or a RAM Address (0xF00000 to 0xFFFFFF).
- The return value is the byte offset from `Source` to the first matching byte. `0` may indicate either "found at `Source`" or "not found".
- Please note that performing searches not expected to yield results can result in significant overhead.

#### DMA Copy

Transfer the data from the address specified in `Source` to the address specified in `Destination`, for the number of bytes specified in `Argument` (size).

Remarks:

- The `Source` must be either a Program Address (0x000000 to Size-of-Program) or a RAM Address (0xF00000 to 0xFFFFFF).
- The `Destination` must be a RAM Address (0xF00000 to 0xFFFFFF).
- When both `Source` and `Destination` point to RAM addresses, overlapping copy ranges are acceptable. (A copy equivalent to `memmove` is performed.)
- If an invalid address range (including the result of the addition) is specified, DMA will not be executed.

#### DMA Set

Transfer the value specified by the lower 8 bits of `Source` to the address specified by `Destination`, for the number of bytes specified by `Argument` (size).

Remarks:

- The upper 24 bits of `Source` are ignored.
- The `Destination` must be a RAM Address (0xF00000 to 0xFFFFFF).
- If an invalid address range (including the result of the addition) is specified, DMA will not be executed.

#### DMA UTF8 to SJIS String

- Executing this DMA operation copies the zero-terminated UTF-8 string set in `Source`, converted to SJIS, to `Destination`.
- The `Source` must be either a Program Address (0x000000 to Size-of-Program) or a RAM Address (0xF00000 to 0xFFFFFF).
- The `Destination` must be a RAM Address (0xF00000 to 0xFFFFFF).

### 0xE00100-0xE00118[io] - Angle

The angle function can quickly calculate the degrees (from 0 to 359) between two points with coordinates (X1, Y1) and (X2, Y2).

```c
VGS_OUT_ANGLE_X1 = x1;
VGS_OUT_ANGLE_Y1 = y1;
VGS_OUT_ANGLE_X2 = x2;
VGS_OUT_ANGLE_Y2 = y2;
// Get (and Set) degree of (x1,y1) and (x2,y2)
int32_t degree = VGS_IO_ANGLE_DEGREE; 
```

> Note that entering `VGS_IO_ANGLE_DEGREE (0xE00110)` will **implicitly output** the calculated value `degree` to `VGS_IO_ANGLE_DEGREE (0xE00110)`.

When `VGS_IO_ANGLE_DEGREE (0xE00110)` is input (or output), inputting 0xE00114 yields the integer-sine, and inputting 0xE00118 yields the integer-cosine.

```c
// Get integer sin/cos
int32_t s = VGS_IN_ANGLE_SIN;
int32_t c = VGS_IN_ANGLE_COS;
```

The standard sin() and cos() functions return double values ranging from -1.0 to 1.0, whereas VGS's integer sine and cosine functions return integers ranging from -256 to 256. Therefore, it can be used directly for fixed-point arithmetic operations where the lower 8 bits represent the fractional part.

The relationship between the sine and cosine of two points is illustrated below.

![./angle.png](./angle.png)

In order to align the specified degree value for the '[OAM](#oam-object-attribute-memory).[rotate](#rotate-of-sprite)' attribute with that for the 'Sin/Cos' function, draw the sprite's character pattern facing right, as depicted in the figure below.

![facing right pattern](./example/03_rotate/player.png)

For a concrete example, please refer to the implementation in [./example/03_rotate/program.c](./example/03_rotate/program.c).

![03_rotate](./example/03_rotate/screen.png)

### 0xE010xx[o] - Background Music (BGM)

- Set the VGM index value to 0xE01000 to play the background music (BGM).
- Set 0 to 0xE01004 to pause BGM playback.
- Set 1 to 0xE01004 to resume BGM playback.
- Set 2 to 0xE01004 to fadeout the BGM.
- Set BGM Master Volume to 0xE01008: 0=0%, 255=100% (default: 255)
- Get BGM Master Volume from 0xE01008

VGS-X can play VGM data compatible with the YM2612 (OPN2).

We recommend using [Furnace Tracker](https://github.com/tildearrow/furnace) to create VGM data compatible with a YM2612(OPN2) FM sound chip.

- Set 3 to 0xE01004 to stop BGM and clear its position.
- Read 0xE0100C (input only, 32-bit) for the current song position from the beginning, in integer 44,100Hz VGM samples.

The library exposes `uint32_t vgs_bgm_position_samples(void)` and `double vgs_bgm_position_seconds(void)`. Seconds are `samples / 44100.0`, preserving the fractional part. The default MC68030 build generates 68881 instructions supported by the bundled Musashi FPU emulation. `double` represents the full 32-bit sample range exactly before division and avoids the loss of precision of `float` during long songs. Compare integer sample timestamps to avoid the conversion and floating-point division cost.

The position counts VGM wait time actually consumed by audio generation. It is not the end of a wait read ahead, host wall time, drawing frames, or register writes. Its units are always 44,100Hz VGM samples, independent of the host output rate. The VGS-X core generates audio at a fixed 44,100Hz. This API describes the generated audio buffer position, which can be ahead of what is audible at the speakers.

- Play, restart, song change, system reset, and explicit stop (`vgs_bgm_stop()`) clear the position to zero. It is also zero before playback. Requests for unregistered song indexes remain ignored.
- Pause holds the position; resume continues it. Resume after stop does not restart playback; issue play instead.
- Natural end without a loop holds the final song position. The remaining buffer and subsequent silence do not advance it.
- A loop rewinds to its start position measured from the beginning of the song, rather than accumulating elapsed time across loops. Rewind happens when the existing VGM command processing executes the loop.
- Mute and zero master volume still advance while playback runs. Fadeout advances while playing and clears the position when it completes and stops. A fadeout while paused holds the position until completion clears it.
- Range: 0..4,294,967,295 samples (about 27h 3m 11.549s). Overflow saturates at the maximum instead of wrapping to zero; loop rewinds and playback resets still apply.

One 32-bit MMIO read loads an atomic audio-side snapshot, so concurrent updates cannot tear the value. Separate API calls take independent snapshots. Playback controls and audio generation retain the existing host serialization requirement. There is currently no seek API.

Compare the song position against an application timestamp table to select an effect. Recomputing the cue from the current position also handles loop rewinds:

```c
#include <vgs.h>

/* Timeline entries are positions from the beginning of the song. */
static const uint32_t cue_samples[] = {0, 22050, 88200};

void update_music_effect(void)
{
    uint32_t position = vgs_bgm_position_samples();
    unsigned int cue = 0;
    while (cue + 1 < sizeof(cue_samples) / sizeof(cue_samples[0]) &&
           cue_samples[cue + 1] <= position) {
        cue++;
    }
    set_effect(cue); /* Application function; recompute so loops rewind too. */
    /* double seconds = vgs_bgm_position_seconds(); */
}
```

### 0xE011xx[o] - Sound Effect (SFX)

- Set the .wav index value to 0xE01100 to play the sound effect (SFX).
- Set the .wav index value to 0xE01104 to stop the SFX.
- Set SFX Master Volume to 0xE01108: 0=0%, 255=100% (default: 255)
- Get SFX Master Volume from 0xE01108

Plays the SFX loaded at the index corresponding to the output value.

The VGS-X ROM cartridge can hold up to 256 .wav files in the following formats.

- Sampling Rate: 44100Hz
- Bit Rate: 16bits
- Number of Channels: 2 (Stereo)

> Please note that while the sound effect functionality is nearly identical to VGS-Zero, the **Number of Channels** differs. (VGS-Zero: 1ch, VGS-X: 2ch)

You can encode to the .wav format compatible with VGS-X by specifying the following options in the `ffmpeg` command:

```bash
ffmpeg -i input.mp3 -acodec pcm_s16le -ar 44100 -ac 2 sfx.wav
```

### 0xE020xx[i] - Gamepad

The VGS-X can capture button inputs from the `D-pad`, `ABXY` buttons, and `Start` button as shown in the diagram below.

![gamepad.png](./gamepad.png)

- When  buttons are pressed, the corresponding input result for 0xE020xx becomes non-zero.
- The cursor keys and left stick are always linked.
- Use the `A` button for confirmation operations.
- Use the `B` button for cancel operations.
- The `X` button is intended for use in operations requiring rapid button presses (e.g., as an attack button in shoot 'em ups).
- The `Y` button is intended for use in auxiliary operations.
- The `Start` button is intended for opening menus or starting games.

The following table shows the button assignments for a typical gamepad:

| VGS-X and XBOX | PC Keybord | Switch | PlayStation | 
|:-:|:-:|:-:|:-:|
| `A` | `Z` | `A` | `Cross` |
| `B` | `X` | `B` | `Circle` |
| `X` | `A` | `X` | `Square` |
| `Y` | `S` | `Y` | `Triangle` |
| `Start` | `Space` | `Plus` | `Options` |

> When using a Switch gamepad (Pro Controller), the positions of the A/B and X/Y buttons are reversed compared to the standard (Xbox) layout.

### 0xE021xx[io] - Gamepad Types

VGS-X supports input from either a PC keyboard, Xbox controller, PlayStation controller, or Nintendo Switch controller.

Reading `0xE02100` allows you to obtain the type of gamepad currently connected.

```c
uint32_t gamepadType = VGS_KEY_TYPE;
switch (gamepadType) {
    case VGS_KEY_ID_KEYBOARD: vgs_putlog("Keyboard connected!"); break;
    case VGS_KEY_ID_XBOX: vgs_putlog("XBOX gamepad connected!"); break;
    case VGS_KEY_ID_SWITCH: vgs_putlog("Switch gamepad connected!"); break;
    case VGS_KEY_ID_PS: vgs_putlog("PlayStation gamepad connected!"); break;
    default: vgs_putlog("Unknown gamepad connected!");
}
```

| Key Identifer | `#define` name |
|:----------------:|:---------------|
| 0 | VGS_KEY_ID_UNKNOWN |
| 1 | VGS_KEY_ID_KEYBOARD |
| 2 | VGS_KEY_ID_XBOX |
| 3 | VGS_KEY_ID_SWITCH |
| 4 | VGS_KEY_ID_PS |

> Additionally, you can overwrite the type of currently connected gamepad by writing a key identifier to `0xE02100`. (This is intended for **debugging purposes only**.)

Reading `0xE02104` to `0xE02114` allows you to obtain the button identifiers for the currently connected gamepad's ABXY or Start buttons.

(Button Identifiers and Strings)

| Button Identifer | `#define` name | Button Name String |
|:----------------:|:---------------|:-------------------|
| 0 | VGS_BUTTON_ID_UNKNOWN | `"UNKNOWN"` |
| 1 | VGS_BUTTON_ID_A | `"A"` |
| 2 | VGS_BUTTON_ID_B | `"B"` |
| 3 | VGS_BUTTON_ID_X | `"X"` |
| 4 | VGS_BUTTON_ID_Y | `"Y"` |
| 5 | VGS_BUTTON_ID_Z | `"Z"` |
| 6 | VGS_BUTTON_ID_S | `"S"` |
| 7 | VGS_BUTTON_ID_CROSS | `"CROSS"` |
| 8 | VGS_BUTTON_ID_CIRCLE | `"CIRCLE"` |
| 9 | VGS_BUTTON_ID_TRIANGLE | `"TRIANGLE"` |
| 10 | VGS_BUTTON_ID_SQUARE | `"SQUARE"` |
| 11 | VGS_BUTTON_ID_START | `"START"` |
| 12 | VGS_BUTTON_ID_SPACE | `"SPACE"` |
| 13 | VGS_BUTTON_ID_PLUS | `"+"` |
| 14 | VGS_BUTTON_ID_OPTIONS | `"OPTIONS"` |

You can retrieve the Button Name String by setting the button ID to `0xE02108` and then specifying the address of RAM with at least 12 bytes of allocated space at `0xE0211C`.

```c
char buf[12];
VGS_OUT_KEY_BUTTON_ID = 14;
VGS_OUT_KEY_BUTTON_NAME = (uint32_t)buf;
// buf will be "OPTIONS\0"
```

### PC keyboard

Call `vgs_keyboard_enabled(ON)` to route keyboard input to the PC keyboard interface. The default is OFF. Read the current mode at `0xE02200`. While enabled, keyboard gamepad emulation and SDL keyboard shortcuts are suspended.

`vgs_keyboard_read((uint32_t)buffer)` writes 256 bytes to guest RAM. Each `VGSK` index contains 1 for a held key or 0 otherwise. Writing the destination to `0xE02204` takes the snapshot. Reading the same register returns 0 on success or 1 if the mode is disabled or the buffer falls outside RAM.

### MIDI input

The SDL2 emulator opens the first available hardware MIDI input port using CoreMIDI on macOS or an ALSA RawMIDI device on Linux. It keeps that port until disconnection and detects devices plugged in after startup.

- `int vgs_midi_check(void)` returns 1 when the port is ready, or 0 when disconnected or unsupported.
- `uint32_t vgs_midi_read(void)` dequeues the oldest event. An empty queue or disconnected port returns 0 immediately.
- `void vgs_midi_clear(void)` discards all unread events. It preserves the connection and currently sounding notes. At the MMIO level, write any 32-bit value to `0xE02304`.

Access the registers as 32-bit words. Each event has bit 31 set and carries its channel (0–15) in bits 27–24. Unused bits are zero.

| Type (bits 30–28) | Event | Bits 15–8 | Bits 7–0 |
|---|---|---|---|
| 000 | Note Off | velocity | note |
| 001 | Note On | velocity | note |
| 010 | Control Change | control | value |
| 011 | Pitch Wheel | signed pitch (high byte) | signed pitch (low byte) |
| 100 | Program Change | 0 | program |
| 101 | Channel Pressure (aftertouch) | 0 | value |
| 110 | Polyphonic Key Pressure (polytouch) | value | note |
| 111 | Reserved | — | — |

Data values other than pitch range from 0 to 127. Pitch occupies bits 15–0 in two’s complement, ranging from −8192 to +8191 with 0 at center. Note On with zero velocity is delivered as Note Off with zero velocity. System messages, including SysEx, are skipped.

The 8 KiB FIFO holds 2,048 events. If a new event arrives while full, the emulator discards the backlog, queues All Sound Off (CC 120, value 0) for channels 0 through 15 in order, then queues the new event. Reset and disconnection clear the FIFO. ROMs should silence active notes when they detect disconnection.

### 0xE030xx[io] - SaveData

This interface allows the program to **save data from RAM to persistent storage (`save.dat`)** and **load previously saved data back into RAM**.

A C++ host can call `void VGSX::setSaveDataPath(const std::string& path)` with a UTF-8 file path, for example `vgsx.setSaveDataPath("saves/slot 1.sram")`. Relative paths resolve from the working directory. This path takes precedence over `setSaveDataDirectory()` for saves, loads, size checks and implicit saves. Call `vgsx.setSaveDataPath("")` to restore `save.dat` in the configured directory (default `./`). Numbered files are unaffected.
The same I/O address is used for both operations, depending on whether it is accessed as an output or an input.

#### Usage

```c
VGS_OUT_SAVE_ADDRESS = (uint32_t)&mydata; // Base RAM address for save/load
VGS_IO_SAVE_EXECUTE = sizeof(mydata);     // Save: write RAM → save.dat
uint32_t size = VGS_IO_SAVE_EXECUTE;      // Load: read save.dat → RAM
```

* Writing a value to `VGS_IO_SAVE_EXECUTE` saves that number of bytes from RAM to `save.dat`.
* Reading from `VGS_IO_SAVE_EXECUTE` loads data from `save.dat` into RAM and returns the number of bytes actually loaded.

#### Remarks

* `VGS_OUT_SAVE_ADDRESS` must specify an address within the RAM range
  **0xF00000 to 0xFFFFFF** (24-bit address space).
* For save operations, the specified size must be between **1 and 0x100000 bytes**, and the address range must not exceed the RAM limit.
* For load operations, if `save.dat` does not exist, has an invalid size, or cannot be read successfully, the load result will be **0**.
* The returned value from a load operation represents the number of bytes loaded into RAM.
* This interface does not perform integrity verification of the save data contents; only file existence, size validity, and read success are checked.

#### Implicit saving

Call `vgs_save_implicit(int on)` or write a nonzero value to `VGS_OUT_SAVE_IMPLICIT` (`0xE0300C`) to save the latest RAM contents of the last save/load region to `save.dat` on normal exit. It is disabled by default; writing zero disables it. Explicit `vgs_save` calls remain available while enabled.

```c
static struct {
    uint32_t score;
    uint32_t stage;
} data;
vgs_load_sized(&data, sizeof(data));
vgs_save_implicit(1);
// Subsequent changes to data are saved on normal exit.
```

* The new `vgs_load_sized(void* addr, uint32_t size)` sets `VGS_OUT_SAVE_LOAD_SIZE` (`0xE03010`) before loading. Specify a valid RAM region of 1 to 0x100000 bytes. It reads the smaller of the file size and requested size, returns the actual number of bytes read, and leaves unread RAM unchanged.
* Implicit saving remembers the requested size, even when the file is shorter. A valid sized load remembers its region even if the file is missing or reading fails, allowing initialized defaults to be saved on first exit.
* The existing `vgs_load(void* addr)` remains compatible: it clears the requested size to zero and loads the entire file, remembering the file size after a successful load. For direct I/O users, the requested size persists until rewritten and defaults to zero.
* A valid explicit save or load request replaces the remembered address and size. Merely setting the address/size registers or issuing a request with an invalid RAM range or size does not change the remembered region. No implicit save occurs before a region has been selected.
* Saving occurs on `vgs_exit`, normal SDL window closure, and runtime destruction. Reset also saves before reinitializing RAM, then clears the implicit setting and region. This lets a selected WRAM region behave like SRAM.
* Changes may be lost if the runtime crashes, receives SIGKILL, or the PC loses power unexpectedly. Use explicit saves as needed.

### 0xE031xx[io] - Large Sequencial File I/O

This interface provides **buffered sequential file I/O in byte units**, designed for recording and replaying **moderate-sized data streams** such as compact input logs or replay data.

All data is accumulated in a **fixed-size internal memory buffer** and written to or read from a file in a single operation.
This interface is **not intended for large or streaming data**.

#### File Model

* Up to **256 sequential files** can be used.
* Files are identified by an **8-bit index (0–255)**.
* Each file is stored as `saveNNN.dat` (`save000.dat` to `save255.dat`) in the save data directory.

#### Write Operation

```c
VGS_IO_SEQ_OPEN_W = index;   // Select file index (0–255)
VGS_IO_SEQ_WRITE  = value;   // Write 1 byte to internal buffer
VGS_IO_SEQ_COMMIT = 0;       // Write buffer to saveNNN.dat
```

1. `VGS_IO_SEQ_OPEN_W` selects the target sequential file.
2. Each write to `VGS_IO_SEQ_WRITE` appends **one byte** to an internal buffer.
3. `VGS_IO_SEQ_COMMIT` writes the buffered data to the file, **overwriting any existing file** with the same index.

#### Read Operation

```c
VGS_IO_SEQ_OPEN_R = index;        // Select file index (0–255)
uint32_t value = VGS_IO_SEQ_READ; // Read next byte
```

1. `VGS_IO_SEQ_OPEN_R` loads the entire file into an internal buffer.
2. Each read from `VGS_IO_SEQ_READ` returns the next byte in sequence.
3. When all buffered data has been consumed, `VGS_IO_SEQ_READ` returns `0xFFFFFFFF`.

#### Buffer Size and Limitations

* The maximum size of a sequential file is limited by a **fixed internal buffer of approximately 64 KB**.
* If the buffer becomes full during a write operation:
  * Additional `VGS_IO_SEQ_WRITE` operations are **silently ignored**.
* There is **no support for streaming, chunked I/O, or incremental flushing**.
* The effective maximum recordable length depends entirely on this internal buffer size.

#### Remarks

* This interface performs **buffered file I/O only**; it is not suitable for large datasets or long-duration recordings.
* No data integrity verification (such as checksums or versioning) is performed.
* This design favors **simplicity and predictability** over scalability.


#### (Write Large Sequencial File)

```c
// Specify the index of the sequential file (0 ~ 255) to write to.
// Note: if another sequential file is open for writing, the previous one will not be committed automatically, resulting in data loss.
VGS_OUT_SEQ_OPEN_W = 0;

// Write 1, 2, 3 (3 bytes) to the sequential file.
VGS_OUT_SEQ_WRITE = 1;
VGS_OUT_SEQ_WRITE = 2;
VGS_OUT_SEQ_WRITE = 3;

// An explicit commit will write to the file (save000.dat).
// The value specified in the commit will be ignored.
VGS_OUT_SEQ_COMMIT = 0;
```

Remarks:

- You cannot write to multiple sequential files simultaneously.
- It is possible to read and write to sequential files simultaneously. However, it is not possible to read and write to the same index file simultaneously.
- Writes are processed in memory, so there is no overhead from disk I/O.
- If another sequential file is open for writing, the previous one will **not** be committed automatically, resulting in data loss.
- Sequential files that were not committed will be lost without being saved.

#### (Read Large Sequencial File)

```c
// Specify the index of the sequential file (0 ~ 255) to read.
VGS_OUT_SEQ_OPEN_R = 0;

// Continue reading data until EOF is detected.
while (1) {
    uint32_t data = VGS_IN_SEQ_READ;
    if (0x100 < data) {
        break; // EOF is detected
    }
    playback_replay(data);
}
```

Remarks:

- When the file reaches EOF, `VGS_IN_SEQ_READ` returns `0xFFFFFFFF`.
- You cannot read to multiple sequential files simultaneously.
- It is possible to read and write to sequential files simultaneously. However, it is not possible to read and write to the same index file simultaneously.
- Since loading is processed in memory, there is no overhead from disk I/O.

### 0xE040xx[in] - Calendar

Retrieves the current date and time.

Coordinated Universal Time (UTC):

- 0xE04000: Year (e.g., 2025)
- 0xE04004: Month (1 to 12)
- 0xE04008: Day of Month (1 to 31)
- 0xE0400C: Hour (0 to 23)
- 0xE04010: Minute (0 to 59)
- 0xE04014: Second (0 to 59)

Local Time Zone:

- 0xE04020: Year (e.g., 2025)
- 0xE04024: Month (1 to 12)
- 0xE04028: Day of Month (1 to 31)
- 0xE0402C: Hour (0 to 23)
- 0xE04030: Minute (0 to 59)
- 0xE04034: Second (0 to 59)

### 0xE050xx[i/o] - Mouse

The mouse interface exposes the current pointer state in screen coordinates (`320x200`) and allows the program to control the VGS-X cursor.

| Address | In | Out | Description |
|:-------:|:--:|:---:|:------------|
| 0xE05000 | Enabled | - | Mouse input enabled flag (`0`: disabled, non-zero: enabled) |
| 0xE05004 | Hidden | Hidden | VGS-X cursor hidden flag (`0`: show, non-zero: hide) |
| 0xE05008 | Moving | - | Whether the mouse moved during the current frame |
| 0xE0500C | X | - | Current mouse X coordinate |
| 0xE05010 | Y | - | Current mouse Y coordinate |
| 0xE05014 | Cursor Pattern | Cursor Pattern | Base character pattern index of the cursor |
| 0xE05018 | Cursor Palette | Cursor Palette | Palette index of the cursor (0 to 1023) |
| 0xE0501C | -256 to 255 | - | Vertical scroll |
| 0xE05020 | -256 to 255 | - | Horizontal scroll |
| 0xE05100 | Left Button | - | Left button pushing state |
| 0xE05104 | Left Click | - | Left click detected during the current frame |
| 0xE05108 | Left Click X | - | X coordinate where the left click started |
| 0xE0510C | Left Click Y | - | Y coordinate where the left click started |
| 0xE05200 | Right Button | - | Right button pushing state |
| 0xE05204 | Right Click | - | Right click detected during the current frame |
| 0xE05208 | Right Click X | - | X coordinate where the right click started |
| 0xE0520C | Right Click Y | - | Y coordinate where the right click started |

Remarks:

- To use the mouse, it must be enabled on the VGS-X system side.
- When the pointer is outside the visible screen, X and Y return `-1`.
- `Moving`, `Left Click`, and `Right Click` are frame-based states.
- The cursor pattern register specifies the base pattern number. A 16x16 cursor consumes four consecutive character patterns.
- The hidden flag controls only the VGS-X cursor. The host runtime may hide or show the OS cursor independently.

Example:

```c
vgs_mouse_setup(128, 0);
if (!vgs_mouse_enabled()) {
    return;
}
vgs_mouse_hidden(OFF);

if (vgs_mouse_left_clicked(&x, &y)) {
    // Handle click
}
```

### 0xE06xxx - YM2612

You can read the current YM2612 playback state for each channel.

- `0xE06000` to `0xE06014`: Channel frequency values for channels 0 to 5 (input only)
- `0xE06100` to `0xE06114`: Channel volume values for channels 0 to 5 (input only)
- `0xE06200` to `0xE06214`: Channel mute flags for channels 0 to 5 (input/output)
- `0xE06300` accepts a 32-bit write containing `(port << 16) | (reg << 8) | data`. Use port 0 or 1. Direct writes share the VGM player’s six channels and also work without a VGM file.

Remarks:

- Frequency values are approximate raw YM2612 `block/fnum` values.
- Volume values are approximate current output amplitudes for each channel.

### 0xE070xx - Debug Switch

You can retrieve push events from switches intended for debugging use.

- `0xE07000`: Switch `0`
- `0xE07004`: Switch `1`
- `0xE07008`: Switch `2`
- `0xE0700C`: Switch `3`
- `0xE07010`: Switch `4`
- `0xE07014`: Switch `5`
- `0xE07018`: Switch `6`
- `0xE0701C`: Switch `7`
- `0xE07020`: Switch `8`
- `0xE07024`: Switch `9`

Remarks:

- Switch input is mapped to the PC keyboard number keys `0` through `9`.
- A switch becomes non-zero only on the frame where the key is newly pressed.

### 0xE7FFF4[out] - Abort

Displays a stack backtrace and terminates the program abnormally.

Note that when compiler optimizations (-O) are enabled, the backtrace may not be captured correctly.

If you plan to use this feature, **temporarily disable compiler optimizations.**

Example output when an Abort occurs with optimizations disabled:

```
[error] Stack trace (FP=0xFFFF74):
[error] #0: 0x001A78 <main+0x1286>
[error] #1: 0x001BDC <crt0+0xA>
```

> From this, you can see that a VGS-X program calls main from the initial entry point crt0.

### 0xE7FFF8[out] - Reset

Issuing a reset request for VGS-X.

### 0xE7FFFC[out] - Exit

Issuing an exit request for VGS-X.

In the [Emulator for Debug (SDL2)](#vgs-x-emulator-for-debug), the value written here becomes the process exit code.

### 0xE8XXXX[i/o] - User-Defined I/O

Addresses from 0xE80000 to 0xE8FFFC can be used as user-defined I/O.

For detailed usage instructions, refer to the [User-Defined I/O](#6-user-defined-io) section in the [Runtime Implementation Guide](#runtime-implementation-guide).

# VGS Standard Library

The **Video Game System Standard Library** is a specification for a C language library designed (standardized) to maintain source code compatibility for user programs across VGS-X and future VGS series as much as possible. This standard specification has been designed with the policy of comprehensively providing all the functions necessary for developing the “Typical 2D Games”.

All hardware functions of the VGS-X specified in this README.md can be utilized from game programs written in C language through this library.

## Static Libraries

| Library | Header File | Desctiption |
|:--------|:--------|:------------|
| [libc.a](#libca---basic-function) (`-lc`) | [vgs.h](./lib/vgs.h) | Basic Function |
| [liblog.a](#libloga---logging-function) (`-llog`) | [log.h](./lib/log.h) | Logging Function |

Since each function specification is documented in Doxygen format within header files, entering the function name in a code editor such as Visual Studio Code with the correct C/C++ plug-in installed will provide the relevant specification suggestions.

## libc.a - Basic Function

`libc.a` is a C library that defines APIs to help develop games on VGS series.

This library is always linked implicitly (`-lc`), so you do not need to specify it with the linker's `-l` option.

Basic Functions can be classified into [Video Game Functions](#video-game-functions) and [Standard Functions](#standard-functions). All these functions can be used by including the header file [vgs.h](./lib/vgs.h).

```c
#include <vgs.h>
```

### (Video Game Functions)

| Category | Function | Description |
|:------|:---------|:------------|
| system | `vgs_abort` | Abort with Stack Backtrace |
| system | `vgs_vsync` | Synchronize the [V-SYNC](#0xe00000in---v-sync) (screen output with 60fps) |
| system | `vgs_user_in` | [User-Defined I/O](#0xe8xxxxio---user-defined-io) (Input) |
| system | `vgs_user_out` | [User-Defined I/O](#0xe8xxxxio---user-defined-io) (Output) |
| cg | `vgs_ptn_copy` | [Copy Character Pattern](#0xd20090-0xd20094-copy-character-pattern). |
| cg | `vgs_ptn_transfer` | [Transfer Character Pattern](#0xd20098-0xd200a0-transfer-character-pattern). |
| cg | `vgs_pal_get` | Get a color code from the [Palette](#palette). |
| cg | `vgs_pal_set` | Set a color code to the [Palette](#palette). |
| cg:bg | `vgs_bg_width` | Get the [Name Table](#name-table) width in [Character Pattern Mode](#0xd20028-0xd20034-bitmap-mode). |
| cg:bg | `vgs_bg_height` | Get the [Name Table](#name-table) height in [Character Pattern Mode](#0xd20028-0xd20034-bitmap-mode). |
| cg:bg | `vgs_chr_width` | Get the Visible [Name Table](#name-table) width in Character Pattern Mode.|
| cg:bg | `vgs_chr_height` | Get the Visible [Name Table](#name-table) height in [Character Pattern Mode](#0xd20028-0xd20034-bitmap-mode). |
| cg:bg | `vgs_put_bg` | Display a character on the [BG](#name-table) in [Character Pattern Mode](#0xd20028-0xd20034-bitmap-mode) |
| cg:bg | `vgs_print_bg` | Display a string on the [BG](#name-table) in [Character Pattern Mode](#0xd20028-0xd20034-bitmap-mode) |
| cg:bg | `vgs_cls_bg_all` | [Clear](#0xd20038-0xd20048-clear-screen) all BGs |
| cg:bg | `vgs_cls_bg` | [Clear](#0xd20038-0xd20048-clear-screen) a specific BG |
| cg:bg+mode7 | `vgs_mode7_enable` | Enable or disable Mode 7 (`bg, ON/OFF`). |
| cg:bg+mode7 | `vgs_mode7_abcd` | Set the inverse affine matrix (`bg, a, b, c, d`), signed 8.8 coefficients; 256 = 1.0. |
| cg:bg+mode7 | `vgs_mode7_camera` | Set the transformation center (`bg, cx, cy`), signed integer logical pixels. |
| cg:bg+mode7 | `vgs_mode7_translate` | Set source translation (`bg, tx, ty`), signed integer pixels. |
| cg:bg+mode7 | `vgs_mode7_frac` | Set source translation fractions (`bg, x, y`), each 0..255 in 1/256px units. |
| cg:bg+mode7 | `vgs_mode7_depth` | Set perspective depth (`bg, degrees`), unsigned angle clamped to 0..75. |
| cg:bg+mode7 | `vgs_mode7_focal` | Set focal length (`bg, pixels`), unsigned logical pixels clamped to 100..4096. |
| cg:bg+mode7 | `vgs_mode7_backdrop` | Set outside-source color (`bg, color`), RGB888; zero means transparent. |
| cg:bmp | `vgs_draw_mode` | [BG Mode](#0xd20028-0xd20034-bitmap-mode) Switching: Bitmap or Character Pattern |
| cg:bmp | `vgs_draw_window` | Set a [window](#0xd2004c-0xd20068-bitmap-graphic-draw) to display only a specific rectangular area in [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode). |
| cg:bmp | `vgs_read_pixel` | Read a [pixel](#0xd2004c-0xd20068-bitmap-graphic-draw) on the BG in [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode)|
| cg:bmp | `vgs_draw_pixel` | Draw a [pixel](#0xd2004c-0xd20068-bitmap-graphic-draw) on the BG in [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode) |
| cg:bmp | `vgs_draw_line` | Draw a [line](#0xd2004c-0xd20068-bitmap-graphic-draw) on the BG in [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode) |
| cg:bmp | `vgs_draw_lineH` | Draw a horizontal [line](#0xd2004c-0xd20068-bitmap-graphic-draw) on the BG in [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode) |
| cg:bmp | `vgs_draw_lineV` | Draw a vertical [line](#0xd2004c-0xd20068-bitmap-graphic-draw) on the BG in [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode) |
| cg:bmp | `vgs_draw_box` | Draw a [rectangle](#0xd2004c-0xd20068-bitmap-graphic-draw) on the BG in [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode) |
| cg:bmp | `vgs_draw_boxf` | Draw a [filled-rectangle](#0xd2004c-0xd20068-bitmap-graphic-draw) on the BG in [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode) |
| cg:bmp | `vgs_draw_clear` | [Clear](#0xd2004c-0xd20068-bitmap-graphic-draw) a specific rectangular area to zero. |
| cg:bmp | `vgs_draw_character` | Draw a [character-pattern](#character-pattern) on the BG in [Bitmap Mode](#0xd20028-0xd20034-bitmap-mode) |
| cg:bg+bmp | `vgs_skip_bg` | [Skip Rendering a Specific BG](#0xd2006c-0xd20078-skip-rendering-a-specific-bg) |
| cg:bg+bmp | `vgs_scroll` | [Scroll](#0xd20008-0xd20024-hardware-scroll) BG |
| cg:bg+bmp | `vgs_scroll_x` | [Scroll](#0xd20008-0xd20024-hardware-scroll) BG (X) |
| cg:bg+bmp | `vgs_scroll_y` | [Scroll](#0xd20008-0xd20024-hardware-scroll) BG (Y) |
| cg:sp | `vgs_sprite_priority` | Set sprite display priority. |
| cg:sp | `vgs_sprite` | Set [OAM](#oam-object-attribute-memory) attribute values in bulk |
| cg:sp | `vgs_sprite_hide_all` | Make all sprites invisible. |
| cg:sp | `vgs_oam` | Get an [OAM](#oam-object-attribute-memory) record. |
| cg:sp | `vgs_sprite_alpha8` | Set the sprite's alpha value with 8-bit precision. |
| bmpfont | `vgs_pfont_init` | [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) Initialization. |
| bmpfont | `vgs_pfont_get` | Acquiring [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) Information. |
| bmpfont | `vgs_pfont_set` | Setting [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) Information. |
| bmpfont | `vgs_pfont_print` | Drawing strings using [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) |
| bmpfont | `vgs_pfont_strlen` | Width of a string displayed in a [Proportional Font](#0xd2007c-0xd2008c-Proportional-font) (in pixels). |
| bmpfont | `vgs_k8x12_print` | Drawing strings using [k8x12 Japanese Font](#0xd2004c-0xd20068-bitmap-graphic-draw). |
| bgm | `vgs_bgm_master_volume` | Set master volume of [background music](#0xe010xxo---background-music-bgm) |
| bgm | `vgs_bgm_master_volume_get` | Get master volume of [background music](#0xe010xxo---background-music-bgm) |
| bgm | `vgs_bgm_play` | Play [background music](#0xe010xxo---background-music-bgm) |
| bgm | `vgs_bgm_pause` | Pause [background music](#0xe010xxo---background-music-bgm) |
| bgm | `vgs_bgm_resume` | Resume [background music](#0xe010xxo---background-music-bgm) |
| bgm | `vgs_bgm_fadeout` | Fadeout [background music](#0xe010xxo---background-music-bgm) |
| bgm | `vgs_bgm_stop` | Stop BGM and clear its position |
| bgm | `vgs_bgm_position_samples` | Get current song position in integer 44,100Hz samples |
| bgm | `vgs_bgm_position_seconds` | Get current song position in fractional seconds (double) |
| sfx | `vgs_sfx_master_volume` | Set master volume of [sound effect](#0xe011xxo---sound-effect-sfx) |
| sfx | `vgs_sfx_master_volume_get` | Get master volume of [sound effect](#0xe011xxo---sound-effect-sfx) |
| sfx | `vgs_sfx_play` | Play [sound effect](#0xe011xxo---sound-effect-sfx) |
| sfx | `vgs_sfx_stop` | Stop [sound effect](#0xe011xxo---sound-effect-sfx) |
| sfx | `vgs_sfx_stop_all` | Stop the all of [sound effects](#0xe011xxo---sound-effect-sfx) |
| gamepad | `vgs_key_up` | Check if the up directional pad is pressed. |
| gamepad | `vgs_key_down` | Check if the down directional pad is pressed. |
| gamepad | `vgs_key_left` | Check if the left directional pad is pressed. |
| gamepad | `vgs_key_right` | Check if the right directional pad is pressed. |
| gamepad | `vgs_key_a` | Check if the A button is pressed. |
| gamepad | `vgs_key_b` | Check if the B button is pressed. |
| gamepad | `vgs_key_x` | Check if the X button is pressed. |
| gamepad | `vgs_key_y` | Check if the Y button is pressed. |
| gamepad | `vgs_key_code` | Retrieve the state of the directional pad and ABXY buttons being pressed in `uint8_t` code format. |
| gamepad | `vgs_key_code_up` | Key code check: D-pad Up |
| gamepad | `vgs_key_code_down` | Key code check: D-pad Down |
| gamepad | `vgs_key_code_left` | Key code check: D-pad Left |
| gamepad | `vgs_key_code_right` | Key code check: D-pad Right |
| gamepad | `vgs_key_code_a` | Key code check: A button |
| gamepad | `vgs_key_code_b` | Key code check: B button |
| gamepad | `vgs_key_code_x` | Key code check: X button |
| gamepad | `vgs_key_code_y` | Key code check: Y button |
| gamepad | `vgs_key_type` | Get the [Gamepad Type](#0xe021xxio---gamepad-types) currently connected.|
| gamepad | `vgs_button_id_a` | Get the [Button ID](#0xe021xxio---gamepad-types) for the A button on the connected gamepad. |
| gamepad | `vgs_button_id_b` | Get the [Button ID](#0xe021xxio---gamepad-types) for the B button on the connected gamepad. |
| gamepad | `vgs_button_id_x` | Get the [Button ID](#0xe021xxio---gamepad-types) for the X button on the connected gamepad. |
| gamepad | `vgs_button_id_y` | Get the [Button ID](#0xe021xxio---gamepad-types) for the Y button on the connected gamepad. |
| gamepad | `vgs_button_id_start` | Get the [Button ID](#0xe021xxio---gamepad-types) for the Start button on the connected gamepad. |
| gamepad | `vgs_button_name` | Get the [Name String](#0xe021xxio---gamepad-types) of the button identifier. |
| mouse | `vgs_mouse_setup` | Set the mouse cursor [pattern](#0xe050xxio---mouse) and palette. |
| mouse | `vgs_mouse_enabled` | Check whether the [mouse](#0xe050xxio---mouse) is enabled. |
| mouse | `vgs_mouse_hidden` | Show or hide the VGS-X [mouse cursor](#0xe050xxio---mouse). |
| mouse | `vgs_mouse_moving` | Check whether the [mouse](#0xe050xxio---mouse) moved in the current frame. |
| mouse | `vgs_mouse_x` | Get the current mouse X coordinate. |
| mouse | `vgs_mouse_y` | Get the current mouse Y coordinate. |
| mouse | `vgs_mouse_left` | Get the current left button pushing state. |
| mouse | `vgs_mouse_right` | Get the current right button pushing state. |
| mouse | `vgs_mouse_left_clicked` | Check for a left click and optionally get the click coordinates. |
| mouse | `vgs_mouse_right_clicked` | Check for a right click and optionally get the click coordinates. |
| save | `vgs_save` | Save [save data](#0xe030xxio---savedata). |
| save | `vgs_load` | Load [save data](#0xe030xxio---savedata).　|
| save | `vgs_load_sized` | Load save data with a requested size limit. |
| save | `vgs_save_implicit` | Enable or disable implicit saving on normal exit. |
| save | `vgs_save_check` | Check the size of [save data](#0xe030xxio---savedata).　|
| save | `vgs_seq_open_w` | Open a [Large Sequencial File](#0xe031xxio---large-sequencial-file-io) for write. |
| save | `vgs_seq_write` | Write a byte data to a [Large Sequencial File](#0xe031xxio---large-sequencial-file-io). |
| save | `vgs_seq_commit` | Commit a [Large Sequencial File](#0xe031xxio---large-sequencial-file-io) for write. |
| save | `vgs_seq_open_r` | Open a [Large Sequencial File](#0xe031xxio---large-sequencial-file-io) for write. |
| save | `vgs_seq_read` | Read a byte data to a [Large Sequencial File](#0xe031xxio---large-sequencial-file-io). |
| [calendar](#0xe040xxin---calendar) | `vgs_utc_year` | Retrieves the current year in UTC. |
| [calendar](#0xe040xxin---calendar) | `vgs_utc_month` | Retrieves the current month in UTC. |
| [calendar](#0xe040xxin---calendar) | `vgs_utc_mday` | Retrieves the current day of month in UTC. |
| [calendar](#0xe040xxin---calendar) | `vgs_utc_hour` | Retrieves the current hour in UTC. |
| [calendar](#0xe040xxin---calendar) | `vgs_utc_minute` | Retrieves the current minute in UTC. |
| [calendar](#0xe040xxin---calendar) | `vgs_utc_second` | Retrieves the current second in UTC. |
| [calendar](#0xe040xxin---calendar) | `vgs_local_year` | Retrieves the current year in the local timezone. |
| [calendar](#0xe040xxin---calendar) | `vgs_local_month` | Retrieves the current month in the local timezone. |
| [calendar](#0xe040xxin---calendar) | `vgs_local_mday` | Retrieves the current day of month in the local timezone. |
| [calendar](#0xe040xxin---calendar) | `vgs_local_hour` | Retrieves the current hour in the local timezone. |
| [calendar](#0xe040xxin---calendar) | `vgs_local_minute` | Retrieves the current minute in the local timezone. |
| [calendar](#0xe040xxin---calendar) | `vgs_local_second` | Retrieves the current second in the local timezone. |

### (Standard Functions)

| Category | Function | Description |
|:------|:---------|:------------|
| stdlib | `vgs_rand` | Obtain a 16-bit [random](#0xe00004io---random) value |
| stdlib | `vgs_rand32` | Obtain a 32-bit [random](#0xe00004io---random) value |
| stdlib | `vgs_rand_get_seed` | Obtain the current [random number](#0xe00004io---random) seed |
| stdlib | `vgs_srand` | Set the [random number](#0xe00004io---random) seed |
| stdlib | `vgs_exit` | [Exit](#0xe7fffcout---exit) process |
| string | `vgs_d32str` | Convert a 32-bit signed integer to a string |
| string | `vgs_u32str` | Convert a 32-bit unsigned integer to a string |
| string | `vgs_memcpy` | High-speed memory copy using [DMA Copy](#dma-copy) |
| string | `vgs_memset` | High-Speed bulk memory writing using [DMA Set](#dma-set)|
| string | `vgs_strlen` | High-Speed string length retrieval using [DMA Search](#dma-search) |
| string | `vgs_sjis_from_utf8` | [Convert UTF-8 string to SJIS using DMA](#dma-utf8-to-sjis-string). |
| string | `vgs_strchr` | Search for specific characters in a string |
| string | `vgs_strrchr` | Search for specific characters in a string that right to left |
| string | `vgs_strcmp` | Compare strings |
| string | `vgs_stricmp` | Case-insensitive string comparison. |
| string | `vgs_strncmp` | Comparing strings of a specific length |
| string | `vgs_strstr` | Search for a specific string in a string |
| string | `vgs_strcpy` | Copy the string. |
| string | `vgs_strcat` | Concatenate two strings. |
| ctype | `vgs_atoi` | Convert a string to an integer. |
| ctype | `vgs_isdigit` | Check if a character is a number |
| ctype | `vgs_isupper` | Check if a character is an uppercase |
| ctype | `vgs_islower` | Check if a character is a lowercase |
| ctype | `vgs_isalpha` | Check if a character is an alphabet |
| ctype | `vgs_isalnum` | Check if a character is an alphabet or a digit |
| ctype | `vgs_toupper` | Convert a lowercase letter to an uppercase letter |
| ctype | `vgs_tolower` | Convert an uppercase letter to a lowercase letter. |
| math | `vgs_degree` | Calculate the [angle](#0xe00100-0xe00118io---angle) between two points (in degrees) |
| math | `vgs_sin` | Calculate integer sine from the [angle](#0xe00100-0xe00118io---angle) in degrees |
| math | `vgs_cos` | Calculate integer cosine from the [angle](#0xe00100-0xe00118io---angle) in degrees |
| math | `vgs_abs` | Calculate the absolute value of an integer. |
| math | `vgs_sgn` | Determine whether an integer is positive, negative or zero. |
| math | `vgs_hitchk` | Rectangular Collision Detection. |

## liblog.a - Logging Function

`liblog.a` is a library that helps with debug logging (print debug).

To use this library, you must specify the `-llog` option at link time.

```c
#include <log.h>
```

| Function | Description |
|:---------|:------------|
| `vgs_print` | Output text to the [console](#0xe00000out---console-output) (no line breaks) |
| `vgs_println` | Output text to the [console](#0xe00000out---console-output) (with line breaks) |
| `vgs_putlog` | Output formatted string logs to the [console](#0xe00000out---console-output). |

`vgs_putlog` can display embedded characters using `%d`, `%u`, and `%s`.

Note that `%d` corresponds to `int32_t` and `%u` corresponds to `uint32_t`. (Using variables of type 16-bit `int` or 8-bit `char` instead will corrupt the stack.)

```c
// Example
vgs_putlog("d32=%d, u32=%u, str=%s", (int32_t)123, (uint32_t)456, "text");
```

# Toolchain

This section provides a **manual for the command-line tools included in this repository**.
These tools are designed to assist each stage of the VGS-X development workflow, such as
building programs, converting assets, and generating ROM images.

You do not need to understand or use all of these tools from the beginning.
Refer to the relevant tools as needed, depending on your implementation details
and development phase.

| Name | Description |
|:-----|:------------|
| [vgsx](#vgs-x-emulator-for-debug) | VGS-X Emulator for Debug |
| [bin2var](#bin2var) | Convert binary files to C language code |
| [bmp2chr](#bmp2chr) | Make [CHR](#character-pattern) data from `.bmp` or `.png` file |
| [bmp2img](#bmp2img) | Make [Bitmap Sprite](#bitmap-sprite) data from `.bmp` or `.png` file |
| [bmp2pal](#bmp2pal) | Make initial [palette](#palette) from `.bmp` or `.png` file |
| [csv2var](#csv2var) | Convert Tiled Map Editor CSV format to binary format. |
| [makeprj](#makeprj) | Create a new project |
| [makerom](#makerom) | Make ROM file from Program and Assets |
| [vgmplay](#vgmplay) | Play a .vgm file from the command line |

## VGS-X Emulator for Debug

Path: [./tools/sdl2/](./tools/sdl2/)

This is a VGS-X emulator built using SDL2.

It is primarily provided for debugging purposes during game development.

```
usage: vgsx [-i]
            [-d]
            [-g /path/to/pattern.chr]
            [-c /path/to/palette.bin]
            [-b /path/to/bgm.vgm]
            [-s /path/to/sfx.wav]
            [--plugin path]
            [-x expected_exit_code]
            [--profile]
            [--no-vsync]
            { /path/to/program.elf | /path/to/program.rom }
```

- Specifying the `-i` option causes the application to launch after the boot logo appears. In this case, the file must be in the ROM format created by [`makerom`](#makerom) command.
- When the `-d` option is specified, the RAM and save data will be dumped when the program exits.
- The `-g`, `-b`, and `-s` options can be specified multiple times.
- Program file (`.elf`) or ROM file (`rom`) are automatically identified based on the header information in the file header.
- The `-x` option is intended for use in testing environments such as CI. If the exit code specified by the user program matches the expected value, the process exits with 0; otherwise, it exits with -1. When this option is specified, SDL video and audio output is skipped.
- Load one trusted user I/O library with `--plugin <path>`, e.g. `vgsx --plugin ./io.dylib game.rom` on macOS. Use a `.dll` on Windows or a `.so` on Linux.

Include [vgsx_plugin.h](tools/sdl2/vgsx_plugin.h) in the plugin and define all three functions below. The header supplies `extern "C"` for C++, `__declspec(dllexport)` on Windows and default visibility on macOS and Linux.

```c
void vgsx_plugin_frame(void);
uint32_t vgsx_plugin_input(uint32_t port);
void vgsx_plugin_output(uint32_t port, uint32_t value);
```

The core handles built-in I/O. Queue requests in `output` using the unchanged port address and value. Return status or results for the addressed port in `input`. The SDL main thread calls `frame` once per executed frame immediately after `tick()` returns and the audio mutex is released. Handle file operations and dialogs here. A synchronous dialog blocks the next frame until it closes. The ROM and plugin define the ports, request and response formats, and file handling.

**In-memory VGM (host API v1)** — Add this optional initializer to the three callbacks above and call `play(data, size)` from `frame` after generating a song. Initialization runs once after startup reset. Legacy plugins need no changes.

```c
#define VGSX_PLUGIN_WITH_INIT
#include "vgsx_plugin.h"

static const VGSX_HostAPI* host;
void vgsx_plugin_init(const VGSX_HostAPI* api)
{
    if (api && api->version >= 1 && api->size >= VGSX_HOST_API_V1_SIZE) host = api;
}

static int play(const uint8_t* data, uint32_t size)
{
    return host && host->vgm_play_memory(data, size);
}
```

- Keep the table and call it on the SDL main thread from init/frame/input/output. Validation and copying hold the audio lock, so prepare the song beforehand. No playback thread is needed. Console mode (`-x`) skips audio generation and position updates.
- `vgm_play_memory` returns 1 and starts asynchronous playback at zero, clearing any ROM song and direct writes. Null, invalid, unsupported or out-of-range input and copy allocation failure return 0 without replacing the song. Reuse or free the input immediately after return. The host releases its copy on stop, replacement, reset or destruction.
- Use raw VGM 1.61–1.71 with an accurate relative EOF, data at or beyond 0x100, one YM2612 and hex commands 52/53, 61–63, 70–7F and 66. Loops require a positive wait. All writes before a wait share a sample. ROM playback retains one write per sample.
- `vgm_position_samples()` reports the same rendered 44,100 Hz sample count as guest `VGS_IN_VGM_POSITION`. It rewinds on loop and saturates at UINT32_MAX. Device buffering delays audible output. `vgm_is_playing()` returns 1 during playback and 0 on pause, stop or processing the end command. Natural end retains position. Call `vgm_stop()` before direct audition to silence the chip, discard pending writes and zero position. Guest playback controls share this player.

**RAM and window controls (host API v2)** — After storing `host` in the initializer above, set all desired flags in one call. All flags default to off.

```c
if (host && host->version >= 2 && host->size >= VGSX_HOST_API_V2_SIZE) {
    host->set_window_options(VGSX_SYSTEM_CURSOR | VGSX_SKIP_UNCHANGED_FRAMES |
                             VGSX_QUIT_SHORTCUT);
}
```

- `ram` borrows `ram_size` writable bytes starting at guest address 0xF00000. Use it only in SDL main-thread callbacks and never free it.
- `VGSX_SYSTEM_CURSOR` keeps mouse input via `-m`, hides the guest cursor and uses the OS pointer.
- `VGSX_SKIP_UNCHANGED_FRAMES` skips uploads and presentation for identical frames while input, audio and emulation continue. Window events force a redraw. CRT mode always redraws.
- `VGSX_QUIT_SHORTCUT` enables Ctrl+Q / Cmd+Q even with guest keyboard input. In the plugin output handler, call `host->set_unsaved_changes(1)` on edits, `host->set_unsaved_changes(0)` after saving and `host->request_quit()` to exit. The next event batch combines requests with window close actions and prompts if dirty. Cancellation or dialog failure keeps the application running. Console mode and direct guest termination bypass confirmation.

With `--profile`, the emulator prints frame phase timings in microseconds every 120 frames and on slow frames (limited to one report per 30 frames): event handling, audio lock wait, mouse input, CPU/VDP execution, scaling/CRT filtering, texture upload, and presentation. `present` includes V-SYNC waiting; `total` excludes the frame limiter's sleep. For example:

```sh
vgsx --profile --ym-analog=real -m game.rom
```

Unfiltered display frames are uploaded at their native resolution. The expanded texture and buffer are allocated only when the CRT filter is first enabled.

The frame limiter uses monotonic 60 Hz deadlines so sleep overshoot does not accumulate an additional delay. Renderer V-SYNC remains enabled by default; use `--no-vsync` to disable it when comparing display wait times. Presentation waits count toward the same frame deadline. `--profile` also prints the renderer name and V-SYNC state. Lag warnings allow 1 ms of scheduling jitter beyond the 16.67 ms frame budget.

## bin2var

Path: [./tools/bin2var](./tools/bin2var/)

Converts a binary file into program code for a const uint8_t array in C language.

For example, it comes in handy when you want to use files such as stage map data, scenario scripts and text, or proprietary image formats within your program.

```
bin2var /path/to/binary.rom [u8|u16|u16l|u16b]
```

Remarks

- The conversion results are output to standard output, so please redirect them for use.
- `u8` : Output input file as numerical values in uint8_t (default)
- `u16` : Output input file as numerical values in uint16_t (default)
- `u16l` : Input files shall be in little-endian (equivalent to `u16`).
- `u16b` : Input files shall be in big-endian.

> The `u16b` option is provided for cases where you wish to use binary files created in big-endian environments, such as the X68000, with VGS-X.

## bmp2chr

Path: [./tools/bmp2chr](./tools/bmp2chr/)

Generates a VGS-X [Character Pattern](#character-pattern) from either  
a 256-color or 16-color `.bmp` (Windows Bitmap) file, **or** a 256-color `.png` file without an alpha channel.

```
usage: bmp2chr [-s sizeMinus1] {input.bmp|input.png} output.chr
```

Remarks:

- The image width and height must be multiples of `(sizeMinus1 + 1) * 8`.
- If `-s` is omitted, `sizeMinus1` is treated as `0`.
- Tiles are read sequentially from the top-left corner in `(sizeMinus1 + 1)×(sizeMinus1 + 1)` tile blocks.

## bmp2img

Path: [./tools/bmp2img](./tools/bmp2img/)

Generates VGS-X [Bitmap Sprite](#bitmap-sprite)–format pixel data from a  
256-color or 16-color `.bmp` (Windows Bitmap) file, or a 256-color `.png` file without an alpha channel.

```
Usage: bmp2img input.(png|bmp) output.img
```

- The image width and height must be multiples of 8.  
- The `.img` files produced by this tool are intended to be linked into your program after being converted with the [bin2var](#bin2var) command.

## bmp2pal

Path: [./tools/bmp2pal](./tools/bmp2pal/)

Generates initial [Palette](#palette) data for VGS-X from either  
a 256-color or 16-color `.bmp` (Windows Bitmap) file, **or** a `.png` file without an alpha channel.

- `.bmp` input produces the legacy 256-color palette data.
- `.png` input can produce up to 16,384 colors (1,024 palettes x 16 colors).

```
usage: bmp2pal input.png palette.dat
```

## csv2var

Path: [./tools/csv2var](./tools/csv2var/)

Convert Tiled Map Editor CSV format to binary format.

```
usage: csv2var input.csv [u8|u16]
```

Remarks

- This is designed to work only with CSV format for layerless Tiled Map Editor; operation with other formats is undefined.
- The conversion results are output to standard output, so please redirect them for use.
- `u8` : Output input file as numerical values in uint8_t (default)
- `u16` : Output input file as numerical values in uint16_t (default)

## makeprj

Path: [./tools/makeprj](./tools/makeprj/)

Create a new game project.

```
Usage: makeprj /path/to/project
```

Remarks:

- The `makeprj` command is a [simple shell script](./tools/makeprj/makeprj).
- The project path must specify a directory that does not exist.
- Project directories created with the `makeprj` command are initialized with Git and include the latest master branch of the suzukiplan/vgsx repository as a submodule at the time of command execution. This ensures compatibility even if VGS-X specifications change. Of course, you can also update the vgsx submodule to the latest state within your game project repository.
- You can rename or move the project's root directory later without any issues.

The steps to update VGS-X to the latest version in your project are as follows:

```bash
cd /path/to/your_project
cd vgsx
git pull origin master
cd ..
git commit -m "update submodule" vgsx
```

> Please note that since submodule initialization always occurs within `make all`, you must commit any submodule updates beforehand.

## makerom

Path: [./tools/makerom](./tools/makerom/)

Generates a ROM file that combines the program and assets into a single file.

```
usage: makerom  -o /path/to/output.rom
                -e /path/to/program.elf
               [-c /path/to/palette.bin]
               [-g /path/to/pattern.chr ...]
               [-b /path/to/bgm.vgm ...]
               [-s /path/to/sfx.wav ...]
```

Remarks:

- The `-g`, `-b`, and `-s` options can be specified multiple times.
- The `-g`, `-b`, and `-s` options can also specify multiple files in the format `-g file1 file2 file3`.
- Files are read sequentially from the specified file.
- The character pattern specified with the first `-g` option is loaded at index 0, and the index of the pattern specified with the second `-g` option is the next one.

## vgmplay

Play a .vgm file from the command line.

```
usage: vgmplay /path/to/bgm.vgm
```

> This command is not built by default, so please build it as needed before use.

# Runtime Implementation Guide

This section is **not intended for developing VGS-X games**.  
It provides guidance and reference information for developers who want to
**implement a runtime environment (emulator or execution platform)**
that runs the VGS-X virtual hardware specification.

The SDL2-based runtime included in this repository is only one reference implementation,
primarily intended for development and verification on PC platforms.
VGS-X is designed as a platform-independent virtual hardware specification,
and developers are free to implement their own runtimes
for other environments or platforms as needed.

The content of this section serves as **design guidance and implementation hints**
to help interpret and realize the VGS-X specification correctly.
Game developers do not need to read this section unless they are interested in
runtime or emulator implementation.

## 1. Setup Your C++ Project

1. Add the [core source code (./src)](./src/) to your C++ project. (For specific examples of the required core source code, refer to [./tools/sdl2/Makefile](./tools/sdl2/Makefile).)
2. `#include "vgsx.h"`
3. You can run the VGS-X emulator via the singleton instance `vgsx` of `VGSX` class.

## 2. Load a game ROM

First, call the `VGSX::enableBootBios` method or the `VGSX::disableBootBios` method to configure whether to boot the BIOS. Then, use the `VGSX::loadRom` method to load your ROM file created with the [`makerom`](#makerom) command.

```c++
vgsx.enableBootBios();
vgsx.loadRom(romData, romSize);
```

Note that the romData area **must not be freed** while VGS-X is running.

> Booting the BIOS is optional, but it is recommended that you boot it whenever possible.

## 3. Main Loop Sequence

While the result of the `VGSX::isExit` method is `false` (while the user program has not terminated), the game runs by repeatedly executing the following processing.

1. Set `vgsx.key.{up|down|left|right|a|b|x|y|start}` to 1 if the [gamepad](#0xe020xxi---gamepad)'s button is pressed, 0 if not pressed.
2. Execute one frame (60fps) of the MC68030 using the `VGSX::tick` method.
3. The `VGSX::getDisplay` method retrieves the pixel data to be displayed and executes screen rendering.
4. The `VGSX::tickSound` method executes the sound processor for one frame (sound buffering interval).

## 4. VGSX::tick

- `VGSX::tick` continuously advances the MC68030 by 4Hz intervals until the user program either inputs [V-SYNC](#0xe00000in---v-sync) or exits.
- The execution interval of `VGSX::tick` must be 60 times per second.
- When executing the `VGSX::tick` method and the `VGSX::tickSound` method in parallel on different threads, you must implement that exclusion control.

## 5. VGS::tickSound

- Typical OS sound APIs perform fixed-size buffering in a separate thread via callbacks, so the `VGSX::tickSound` method assumes it will be called within that callback.
- The `VGSX::tickSound` method must be executed at intervals corresponding to the buffer size of the PCM (44100Hz, 16bits, 2ch) specified as an argument.

## 6. User-Defined I/O

When using user-defined I/O, describe the callback processing for when the user-defined I/O is executed using the `VGSX::subscribeInput` method or the `VGSX::subscribeOutput` method before calling the `VGSX::tick` method. 

```c++
// Subscribe Input
vgsx.subscribeInput([](uint32_t port) {
    uint32_t result = myInputFunction(port);
    return result;
});

// Subscribe Output
vgsx.subscribeOutput([](uint32_t port, uint32_t value) {
    myOutputFunction(port, value);
});
```

By utilizing user-defined I/O, you can implement native processing that cannot be implemented on the MC68k side, such as retrieving Steam leaderboards and unlocking achievements.

# License

This section lists the licenses of the software and assets related to VGS-X.

Although VGS-X is built using multiple open-source components,
**not all of them are strictly required in every use case**.
Each library listed below serves a different purpose and has a different role
within the overall system.

## Required (Used Internally by VGS-X)

The following components are used internally by the VGS-X virtual hardware
and its reference implementation, and are considered **required parts of VGS-X**:

- MC680x0 Emulator - [Musashi](https://github.com/kstenerud/Musashi)
  - Copyright © 1998-2001 Karl Stenerud
  - License: [MIT](./LICENSE-Musashi.txt)
- FM Sound Chip Emulator - [ymfm](https://github.com/aaronsgiles/ymfm)
  - Copyright (c) 2021, Aaron Giles
  - License: [3-clause BSD](./LICENSE-ymfm.txt)
- Japanese Font - [k8x12](https://littlelimit.net/k8x12.htm)
  - Created by Num Kadoma
  - License: [Free Software](./LICENSE-k8x12.txt)
- [VGS-X](https://github.com/suzukiplan/vgsx) and VGS Standard Library for MC68030
  - Copyright (c) 2025-2026 Yoji Suzuki.
  - License: [MIT](./LICENSE-VGSX.txt)

## Optional (Runtime Implementation Dependent)

The following component is **not required by the VGS-X specification itself**.
It is only necessary when developing or using the SDL2-based runtime implementation
included in this repository.

- [SDL2](https://www.libsdl.org/)
  - Copyright (C) 1997-2025 Sam Lantinga <slouken@libsdl.org>
  - License: [ZLIB License](./LICENSE-SDL2.txt)

If you implement your own runtime environment or target a platform
that does not rely on SDL2, this dependency is not required.
