<p align="center"><img src="https://avatars.githubusercontent.com/u/135211890?s=128&c=0" alt="umskt logo"/></p>

<h1 align="center"><b>U</b>niversal <b>MS</b> <b>K</b>ey <b>T</b>oolkit (UMSKT)</h1>

<p align="center">An open source toolkit designed to research Microsoft Pre-Vista licensing mechanisms</p>
<hr />

**Connect with us**

[![Discord](https://img.shields.io/discord/1154155510887620729?label=discord&color=%235865F2)](https://discord.gg/PpBSpuphWM)
[![libera.chat - #mspid](https://img.shields.io/badge/libera.chat-%23mspid-brightgreen)](https://web.libera.chat/gamja/?nick=Guest?#mspid)
[![Zulip chat](https://img.shields.io/badge/zulip-join_chat-brightgreen.svg)](https://umskt.zulipchat.com)

----

| CI Build status |
| ------------ |
| [![Windows x86+64](https://github.com/UMSKT/UMSKT/actions/workflows/windows-x86-x64.yml/badge.svg)](../../actions/workflows/windows-x86-x64.yml) |
| [![Windows ARM](https://github.com/UMSKT/UMSKT/actions/workflows/windows-arm.yml/badge.svg)](../../actions/workflows/windows-arm.yml) |
| [![macOS](https://github.com/UMSKT/UMSKT/actions/workflows/macos.yml/badge.svg)](../../actions/workflows/macos.yml) |
| [![Linux](https://github.com/UMSKT/UMSKT/actions/workflows/linux.yml/badge.svg)](../../actions/workflows/linux.yml) |
| [![FreeBSD](https://github.com/UMSKT/UMSKT/actions/workflows/freebsd.yml/badge.svg)](../../actions/workflows/freebsd.yml) |
| [![DOS](https://github.com/UMSKT/UMSKT/actions/workflows/dos.yml/badge.svg)](../../actions/workflows/dos.yml) |

------

### Plan of Action / ToDo List

In light of the recent exponential interest in this project I've decided to put updates of this project here:

[Please see ticket #8 for more information](https://github.com/UMSKT/UMSKT/issues/8)

------

### **FAQ**

#### **What does it do?**

* This program is a tool for researching and experimenting with retro Microsoft product licensing, for products released before 2012.

#### **How does it work?**

* [Enderman's XPKeygen Readme explains everything in detail.](https://github.com/Endermanch/XPKeygen)

#### **How do I use it?**

* It all comes down to four simple steps:

------

### System Requirements
#### MS-DOS
* i386 processor or better
* MS-DOS 6.22 or later
* Any DOS-based version of Windows
* Windows NT 4.0 or later (via NTVDM)
#### Windows (x86)
* Pentium processor or better (Pentium 4 recommended, Haswell or equivalent best)
* Windows 98 First Edition or later
* Windows NT 4.0 or later
#### Windows (x64)
* Windows NT 5.2 (Windows XP x64, Windows Server 2003) or later
* Haswell or equivalent recommended
#### Windows (ARM64)
* Windows 11 21H2 or later
#### macOS
* Apple Silicon or x86_64 processor
* macOS 26 Tahoe or later
#### Linux
* modern ARM, x86, or x86_64 processor
* Latest version of your Linux distro

------

### **Usage**
#### 1. Download the latest version of UMSKT

* *(GitHub account required)*
    * Download the latest experimental version using the Actions tab ([Windows x86/x64](../../actions/workflows/windows-x86-x64.yml?query=branch%3Amaster+is%3Asuccess), [Windows ARM](../../actions/workflows/windows-arm.yml?query=branch%3Amaster+is%3Asuccess), [Linux](../../actions/workflows/linux.yml?query=branch%3Amaster+is%3Asuccess), [macOS](../../actions/workflows/macos.yml?query=branch%3Amaster+is%3Asuccess), [FreeBSD](../../actions/workflows/freebsd.yml?query=branch%3Amaster+is%3Asuccess), [DOS](../../actions/workflows/dos.yml?query=branch%3Amaster+is%3Asuccess))


* *(GitHub account \*not\* required)*
    * Download the latest release for your operating system and architecture from [the releases page](../../releases)
    * Download the latest experimental version from [the nightly release](../../releases/tag/nightly). It is built each day from the newest commit.

> [!IMPORTANT]
> Before continuing, please ensure you have the `umskt` executable extracted and on UNIX-like systems, have execution permissions (`chmod +x umskt`).

#### 2. Run `umskt` to generate a key, or add `--help` or `-h` to see more options.
> [!IMPORTANT]
> On macOS, like all unsigned executables, you'll need to hold Ctrl while right clicking and selecting Open to actually open it.

#### 3. *(Activation step for `Retail` and `OEM` only)*
* After installation, you will be prompted to activate Windows.


* Select the **telephone activation** method, then, run `umskt -i <Installation ID>` using the `Installation ID` the activation Wizard provides for you
   * If you're activating a non-Windows product, use `umskt -i <Installation ID> -m <Product>`, where `<Product>` is one of `OFFICEXP`, `OFFICE2K3`, `OFFICE2K7`, `PLUSDME`, or `OFFICEACC`
   * If activating Office 2003/2007, use `umskt -i <Installation ID> -m <Product> -p <Product ID>`

#### 4. Profit!


------


### Authors
The list of people who have helped to bring the XP generation to where it is now:
* z22
* MSKey
* diamondggg
* pottzman
* david4599
* Endermanch
* Neo-Desktop
* WitherOrNot
* TheTank20
* InvoxiPlayGames
* brakmic
* techguy16

(the list will be updated to add more collaborators)

------

### **Development Requirements:**

* `build-essential`
  * `cmake`
  * `make`
  * `gcc`
  * `g++`
* `git`

#### Build Steps:

1. `git clone https://github.com/UMSKT/UMSKT`
2. `cd UMSKT/build`
3. `cmake ..`
4. `make`

The Windows x86/x64 and MS-DOS programs are built with [clang-retro](https://clang-retro.github.io/). Refer to [doc/BUILDING.md](doc/BUILDING.md) for all targets, [doc/TESTING.md](doc/TESTING.md) for the unit tests and [doc/RELEASING.md](doc/RELEASING.md) for versions and releases.


-----

### **Known Ports**

| Language | Author    | Repo URL                                                  |
|----------|-----------|-----------------------------------------------------------|
| Rust     | Alex Page | [anpage/umskt-rs](https://github.com/anpage/umskt-rs)     |
| Python   | techguy16 | [techguy16/umsktpy](https://github.com/techguy16/umsktpy) |
