# GTX1060 RGB Control 2.2

**[Download 2.2 for Windows x64 (ZIP)](https://github.com/Uz-Partizan/GTX1060-RGB-Control/releases/download/v2.2/GTX1060_RGB_Control_v22.zip)**

[Русский](README_RU.md)

Independent RGB lighting control for **Gigabyte GTX 1060 D5 3G (GV-N1060D5-3GD)**. No RGB Fusion or AORUS ENGINE required.

## Use

1. Extract the archive. Close other RGB tools and GPU-Z.
2. Run `GTX1060_RGB_Control_v22.exe`.
3. Choose a color and brightness, then click **Apply**.
4. To retain the color after shutdown, verify lighting and FAN STOP, then click **Save to GPU** and confirm.

**Turn off** sets RGB to zero, including the FAN STOP light. Settings contains diagnostics, local profile and optional auto-apply. Disable auto-start before moving or removing the utility. No background process is needed when GPU saving works.

## Compatibility

- PCI ID `10DE:1C02 / 1458:3742` only.
- Windows x64. The author tested version 2.2 on the supported card. The test log in [source/TEST_RESULTS.txt](source/TEST_RESULTS.txt) covers 47 simulated checks.
- Unsigned executable. Do not bypass Windows security. If a transfer fails, restart before retrying. Other cards are not supported.

GPL-2.0-or-later. [Credits](NOTICE.md). Independent project, not affiliated with Gigabyte or NVIDIA.

## Support

If this free utility helped you, you can [support the author on Boosty](https://boosty.to/partizan). Donations are entirely optional.
