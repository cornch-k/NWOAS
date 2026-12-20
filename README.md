# NWOAS — Native Windows on Apple Silicon

Personal research project aiming to boot Windows 11 ARM natively on a
user-owned Apple Silicon Mac (Mac mini M1), in the same spirit as Asahi
Linux or the broader Windows-on-ARM community: legitimate bootloader,
firmware, and driver development built on public hardware documentation
and open-source components (m1n1, Project Mu). All work targets only
the author's own hardware.

## Boot chain

```
Apple Boot ROM -> iBoot -> m1n1 (EL2 mediation)
  -> guest m1n1 -> Project Mu UEFI -> internal-SSD Windows Boot Manager
  -> Windows 11 ARM64 desktop
```

The current system runs Windows as an ARM64 guest under m1n1 EL2 mediation,
not as hypervisor-free bare-metal Windows. A second Mac still supplies boot
orchestration and runtime service transport. Native driver and standalone boot
support are goals, not completed outcomes.

## Current status — 2026-11-19

Windows 11 ARM64 still runs as a guest under m1n1 EL2 mediation, with a second
Mac (a MacBook) hosting the hypervisor run and service transport. The items
below are what has been observed on the Mac mini itself; "built" means compiled
and host-tested only, not yet run on the hardware.

| Area | State on the Mac mini (J274) |
|---|---|
| Display | HV-owned DCP scanout, selectable resolutions, HDMI monitor reconnect |
| GPU | WDDM driver based on [windows-on-m1](https://github.com/paulsmir/windows-on-m1) (patch series P22-P35 in `NWOAS/port-j274/gpu/driver-p15`). D3D11 feature level 11_1 and D3D12 12_1 for ARM64 apps; desktop, Cinebench 2026 UI and D3D11/D3D12 draw tests render. Edge renders through `--use-angle=d3d11on12`; the default Edge path crashed because the D3D11 format answers lacked MULTISAMPLE_RENDERTARGET, fixed in 2771 (built). No OpenGL, Vulkan, x64 user-mode driver or video decode yet |
| Internal speaker | Works (PortCls driver, speaker thermal protection from the amp V/I sense, 21 dB gain stage) |
| Wi-Fi (BCM4378) | WiFiCx driver: WPA2-Personal connection, internet access, 433 Mbps link, 200-450 Mbps downloads. The link re-associates about every 250 s; fix built (s258k) |
| Bluetooth | Firmware boot and rings up from the hypervisor (S261 stages 1-8); the Windows Bluetooth stack does not start yet |
| CPU | All eight cores. Cinebench 2026 (11-18): multi-core 1952, single-thread 272 with the core-class table off. Windows shows the processor as "Not Specified"; SMBIOS fix built |
| Power | Opt-in HV changes (S260): idle 13.7 W -> 10.85 W with WFI |
| Storage | Emulated NVMe, one command at a time (about 11k random 4K IOPS); concurrent queue (g262P) under test |

Details: [handoff 2026-11-19](NWOAS/HANDOFF-2026-11-19.md),
[roadmap](NWOAS/ROADMAP-2026-11-17.md),
[GPU plan](NWOAS/research-20261118/gpu/GPU-REAL-DRIVER-PLAN.md).
Remaining: standalone boot without the second Mac, USB-C, sleep, x64 apps on
the GPU, OpenGL/Vulkan, video decode.

## Earlier status — 2026-09-10

Windows 11 ARM64 boots from the Mac mini M1 internal SSD with Tahoe firmware
retained. All eight CPU cores execute Windows workloads, and Windows sees
15.08 GB (about 14.05 GiB) of RAM. Native UEFI code reads the hardware PMU clock
at boot and selects performance-core P-state 12. S193/S200 boot and checksum
tests passed with both initial and late host CPU-state writes removed.

Official Cinebench 2026.1.3 ARM64 CPU multi-core completed at **1888.454 points**
(S218 on S216, one run, 635.4-second render, native exit0, no timeout). The prior
S196 run scored1905.281; the0.883% difference is not an isolated improvement or
regression measurement. This is native ARM64 CPU execution under the current
EL2-mediated system. A matching same-Mini macOS baseline has not been measured.
CPU speed/name metadata in Windows remains incorrect.

The S215/S216 source-built guest prefix and UEFI guard their fixed BootArgs/ADT
copies against overlap with the running firmware and reserve their lifetime
before OS allocation. Two S216 Windows boots passed short integration, and
10GiB was verified word by word over three passes. The second boot also passed
five-minute active reads and a thirty-minute mixed CPU/read soak. A recovered static DTS also
rebuilds the exact existing DTB; the complete S216 pipeline reproduces the same
payload. The DTB's historical upstream revision remains unconfirmed.

The storage path still presents an emulated NVMe interface, with a target-side
C data path. S230 also owns synthetic PCI/control/admin in target C; host NS2
service transport and boot/DCP orchestration remain. The S163 50µs interrupt
reassert delay passed the recorded 30-minute soak; these bounded passes follow earlier watchdog
failures, whose complete cause remains unresolved. A dedicated 256MiB write-through
file passed verification of every 64-bit word in S193 and S200, with identical
SHA-256 hashes. These bounded tests are not a production stability claim.

Standalone boot, native networking and GPU drivers, reliable USB-C and display
hotplug, power management, and the intended SSD partition layout remain work in
progress. The active Windows volume is about 24.8 GB, not a completed 128/128 GB
split. The live keyboard and trackpad were enumerated under USB-A; an empty
USB-C root hub does not demonstrate USB-C device-transfer success.

S230 integrates the bounded C admin-ring and control frontend with the existing
ANS data path. Two Windows boots, 256 MiB full-word write/read, 10 GiB x3 memory, a ten-minute
mixed soak, clean-reboot persistence and five-minute active reads passed.
An occasional read-latency outlier remains. Qualification is recorded in the
[S230 results](NWOAS/nwoas_scripts/native-s230/README.md). This reduces host
rendezvous for controller management; no overall speedup has been measured.
S224 is the prior bounded-qualified fallback. See the
[execution-mode explanation](NWOAS/nwoas_scripts/native-s230/EXECUTION-MODE.md).

Start with the [session record](NWOAS/NWOAS-STATUS-2026-09-10-SESSION.md),
[Cinebench evidence](NWOAS/nwoas_scripts/bench-s218/result.json),
[host CPU-init removal](NWOAS/nwoas_scripts/cpufreq-s193/hardware-result.json), and
[companion source patches](NWOAS/nwoas_scripts/publish-s217/companion/README.md).
Historical stage files preserve unsuccessful experiments and are not current
installation instructions. Build success alone is not hardware success.

## Layout

- `NWOAS/` — this project: autounattend/Windows PE answer files, prebuilt
  m1n1 test binaries, hardware reference driver headers, and helper
  scripts used across boot experiments.
- `macvdmtool/` — a small macOS CLI tool for driving another Apple Silicon
  device's DFU/serial console over USB-C (see below).

Two larger companion components this project builds on are maintained as
their own repositories. This snapshot includes pinned-base patches and additional
source files for local modifications (including modified submodules):

- [AppleWOA/apple_silicon_platforms_mu](https://github.com/AppleWOA/apple_silicon_platforms_mu) — Project Mu-based UEFI firmware for Apple Silicon
- [AppleWOA/m1n1_windows](https://github.com/AppleWOA/m1n1_windows) — a fork of [m1n1](https://github.com/AsahiLinux/m1n1) adapted for Windows boot

Raw diagnostic run logs and Windows installation media/binaries used
locally during development are not included here (large and/or not
suitable for redistribution).

## macvdmtool

A serial-console/DFU helper tool that lets one Apple Silicon Mac control
another over a single USB-C cable — see
[`macvdmtool/main.cpp`](macvdmtool/main.cpp) and its `Makefile`. Build
with the Xcode command-line tools and `make`; run with
`sudo ./macvdmtool <command>` (see source for the full command list).

This is a fork based on portions of
[ThunderboltPatcher](https://github.com/osy/ThunderboltPatcher) and
[AsahiLinux/macvdmtool](https://github.com/AsahiLinux/macvdmtool),
licensed under Apache-2.0:

- Copyright (C) 2019 osy86. All rights reserved.
- Copyright (C) 2021 The Asahi Linux Contributors

## License

This repository is licensed under the [MIT + NO CLAUDE License (`MITNC-1.0`)](LICENSE)
(`SPDX-License-Identifier: LicenseRef-MITNC-1.0`). It applies to the work authored
in this project. Third-party and upstream-derived material keeps its original
license and notices: `macvdmtool/` (Apache-2.0, see `macvdmtool/LICENSE`), files
taken from or patching m1n1, Project Mu, Mesa and windows-on-m1 (see the file
headers and the `THIRD_PARTY.md` / `LICENSE.*` files next to them).

## Note

Historical root `NWOAS/autounattend.xml` contains automatic disk-wipe directives;
do not reuse it for the current dual-boot work. The current guarded Setup package
is under `NWOAS/nwoas_scripts/setup-repair/`. No Windows binaries or modified
installation images are included in this update.

The subsequent [S223 FD-tail configuration](NWOAS/nwoas_scripts/loader-s223/README.md) passed eight-core integration, 10 GiB memory over three passes, 15 minutes of mixed CPU/read checks and five minutes of active reads. It preserves S216 code bytes while supplying the missing 480 KiB copy tail. S223 has no Cinebench result and remains host-mediated. See the [morning handoff](NWOAS/NWOAS-MORNING-2026-09-10.md).
