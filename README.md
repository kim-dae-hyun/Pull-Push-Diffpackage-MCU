# Pull-Push-Diffpackage-MCU

A Windows GUI tool for comparing a base firmware image with a new image and generating a differential update package (`.up`) for MSP430 MCUs. The diff represents changes as copies of existing data (shift operations) and writes of new data (fragment operations).

## Features

- Compare firmware in TI-TXT or binary format
- Generate differential packages with Pull- or Push-preferred matching
- Output TI FOTA packages and, optionally, TI-TXT package files
- Create separate application and vector binary files from TI-TXT images
- Optional suffix-array matching and debug output of intermediate matching results
- Inspect the generated data in the dialog's Diff tab

## Input Images

Both input files must use the same format. TI image mode is enabled by default.

### TI-TXT

In TI image mode, select `.atxt` files. The input must use TI-TXT records beginning with `@` followed by an address and end with the `q` terminator. The application region is processed starting at `0x8000`, and the vector region starting at `0xFF80`. Gaps between populated address ranges are filled with `0xFF`. The tool reads version information from the image's settings area and uses reset-vector data when generating the package.

### Binary

Uncheck **TiTxt Image** and select `.bin` or another binary file. The tool compares the input byte sequences directly without translating addresses, so make sure the two images have compatible starting addresses and layouts.

The GUI requires each input image to be smaller than 64 KiB. TI-TXT application data is processed according to the 16-bit address space and MCU memory map.

## Usage

1. Open `DhDiffGenerator.sln` in Visual Studio and run the `DhDiffGenerator` project.
2. Set **TiTxt Image** to match the input file format.
3. Select the current firmware under **Base Image** and the firmware to update to under **New Image**.
4. Adjust options if needed, then click **Generate Image**.
5. Check the generated package path and inspect the output bytes in the **Diff** tab.

By default, the output `.up` filename is made from the base image name, `-2-`, and the new image's filename. For example, `base.atxt` and `firmware.atxt` produce a file named `base-2-firmware.up`.

## Options and Output Files

- **TiTxt Image**: Converts TI-TXT images into address-based binary images before comparison. Enabled by default.
- **Create Bin Image**: Creates separate application and vector binary files from each TI-TXT input. Enabled by default; files are saved alongside the input as `.bin` and `_Vector.bin`.
- **TI TXT Output**: Also saves the package bytes as a TI-TXT text file at the specified download address. The default address is `0x10000`; the output has a `.txt` extension.
- **Quick Suffix Array**: Uses suffix-array-based matching. Enabled by default. When disabled, the alternative pattern-search path is used.
- **Save DebugInfo**: Saves intermediate matching and sorting results in the input image's directory.
- **Operation Prefer**: Selects Pull- or Push-preferred matching. Pull is selected by default.

In TI-TXT image mode, the `.up` file contains a FOTA header (CRC length and value, base and target versions, and the new application reset vector), followed by shift and fragment data. In binary mode, the differential package data is saved directly. Before deploying a package to a device, verify compatibility with the target bootloader, memory map, and version requirements.

## Build Requirements

- Windows and Visual Studio 2017 (platform toolset `v141`)
- Visual C++ MFC and Windows 10 SDK `10.0.17763.0`
- Solution configurations: Debug/Release, Win32/x64

Open `DhDiffGenerator.sln` in Visual Studio and build the `DhDiffGenerator` project. The solution also references `MSP430BootAppMerger` and `MSP430FotaImageVerifier` through relative paths outside this repository. If those projects are not checked out alongside this repository, build the `DhDiffGenerator` project directly instead of building the entire solution. MFC is configured for dynamic linking.

## Source Layout

- `DhDiffGenerator/` — MFC GUI, image loading/conversion, and package output
- `DhDiffGenerator/DhDiffLib/` — Image matching, Pull/Push selection, and shift/fragment generation
- `DhDiffGenerator/FotaAddressDef.h` — MSP430 memory map and FOTA package definitions
- `DhDiffGenerator/CRCLib.cpp`, `CRCLib.h` — CRC calculation
- `DhDiffGenerator/bzlib/`, `DhDiffGenerator/lz4/` — Compression-related source files

Before deploying a differential package to a device, verify the target MCU's memory map, bootloader compatibility, and firmware version information.
