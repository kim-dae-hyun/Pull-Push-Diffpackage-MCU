# Pull-Push-Diffpackage-MCU

A Windows GUI tool for comparing firmware images and generating differential update packages (`.up`) for **MSP430 microcontrollers**.

The tool compares a base firmware image with a new firmware image and represents the required changes using:
- **Shift operations** — reuse data already present in the base image.
- **Fragment operations** — write new data that is not available in the base image.

It supports Pull-preferred and Push-preferred matching strategies.

## Overview

Firmware updates can require transmitting an entire image even when only a small part has changed. This project generates a differential package so that the target firmware can be reconstructed from the existing image and the update data.

The diagrams below illustrate the differential package concept and the generation/update flow.

## Differential Package

![Differential package structure](DiffPackage.png)

## Differential Package Generation and Update Flow

![Differential package generation and update flow](DiffPackage2.png)

## Features

- Compare firmware images in **TI-TXT** or **binary** format.
- Generate differential packages using **Pull-preferred** or **Push-preferred** matching.
- Generate TI FOTA packages and, optionally, TI-TXT package files.
- Create separate application and vector binary files from TI-TXT images.
- Use suffix-array-based matching, or the alternative pattern-search path.
- Optionally save intermediate matching and sorting results for debugging.
- Inspect generated data in the application's **Diff** tab.

## Input Images

Both input files must use the same format. TI image mode is enabled by default.

### TI-TXT

In TI image mode, select `.atxt` files. The input must use TI-TXT records beginning with `@` followed by an address and end with the `q` terminator.

- The application region is processed starting at `0x8000`.
- The vector region is processed starting at `0xFF80`.
- Gaps between populated address ranges are filled with `0xFF`.
- Version information is read from the image's settings area.
- Reset-vector data is used when generating the package.

### Binary

Uncheck **TiTxt Image** and select `.bin` or another binary file. The tool compares the input byte sequences directly without translating addresses. Ensure that both images have compatible starting addresses and memory layouts.

The GUI requires each input image to be smaller than 64 KiB. TI-TXT application data is processed according to the 16-bit address space and MCU memory map.

## Usage

1. Open `DhDiffGenerator.sln` in Visual Studio.
2. Build and run the `DhDiffGenerator` project.
3. Set **TiTxt Image** according to the input file format.
4. Select the current firmware as **Base Image**.
5. Select the firmware to update to as **New Image**.
6. Adjust the generation options as required.
7. Click **Generate Image**.
8. Check the generated package path and inspect the output bytes in the **Diff** tab.

By default, the output `.up` filename is formed from the base image name, `-2-`, and the new image filename.

For example:

```text
base.atxt + firmware.atxt -> base-2-firmware.up
```

## Options and Output Files

| Option | Description |
|---|---|
| **TiTxt Image** | Converts TI-TXT images into address-based binary images before comparison. Enabled by default. |
| **Create Bin Image** | Creates separate application and vector binary files from each TI-TXT input. Enabled by default. Files are saved alongside the input as `.bin` and `_Vector.bin`. |
| **TI TXT Output** | Also saves the package bytes as a TI-TXT text file at the specified download address. The default address is `0x10000`; the output has a `.txt` extension. |
| **Quick Suffix Array** | Uses suffix-array-based matching. Enabled by default. When disabled, the alternative pattern-search path is used. |
| **Save DebugInfo** | Saves intermediate matching and sorting results in the input image's directory. |
| **Operation Prefer** | Selects Pull- or Push-preferred matching. Pull is selected by default. |

### Package contents

In TI-TXT image mode, the `.up` file contains a FOTA header with CRC length and value, base and target versions, and the new application reset vector, followed by shift and fragment data.

In binary mode, the differential package data is saved directly.

> Before deploying a package to a device, verify compatibility with the target bootloader, memory map, and firmware version requirements.

## Build Requirements

- Windows
- Visual Studio 2017
- Visual C++ platform toolset `v141`
- Microsoft Visual C++ MFC
- Windows 10 SDK `10.0.17763.0`
- Solution configurations: Debug / Release
- Solution platforms: Win32 / x64

Open `DhDiffGenerator.sln` in Visual Studio and build the `DhDiffGenerator` project.

The solution also references `MSP430BootAppMerger` and `MSP430FotaImageVerifier` through relative paths outside this repository. If those projects are not available alongside this repository, build the `DhDiffGenerator` project directly instead of building the entire solution.

MFC is configured for dynamic linking.

## Source Layout

```text
Pull-Push-Diffpackage-MCU/
├── DhDiffGenerator/
│   ├── DhDiffLib/              # Image matching and differential generation
│   ├── FotaAddressDef.h        # MSP430 memory map and FOTA definitions
│   ├── CRCLib.cpp
│   ├── CRCLib.h                # CRC calculation
│   ├── bzlib/                  # Compression-related source
│   └── lz4/                    # Compression-related source
├── DhDiffGenerator.sln
├── DiffPackage.png
├── DiffPackage2.png
└── README.md
```

## Notes

The generated package must be compatible with the target device's bootloader and memory layout. Validate the package and update procedure on the intended hardware before deploying it to production devices.
