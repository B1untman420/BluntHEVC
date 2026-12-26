# Blunt HEVC Extension

This x64 Windows Media Foundation Transform advertises HEVC video input and decodes with the included FFmpeg 6.1.3 shared libraries. Only applications that use Windows Media Foundation transform discovery can use it; apps with their own media stack may not.

## Install or uninstall

Run `Install&Uninstall.bat` as administrator and choose **1. Install** or **2. Uninstall**. In a source checkout, build the solution as **Release | x64** first; the batch file will use the package staged in `dist\BluntHEVC-x64`. In the release package, run the batch file beside `BluntHEVCDecoder.dll`.

## Which app should I use?

After installing, right-click your video and choose **Play with Blunt HEVC**. This opens it in the 64-bit version of the classic **Windows Media Player**.

Windows includes two copies of Windows Media Player. **Open with > Windows Media Player** and the Start menu shortcut open the 32-bit one, which cannot load this 64-bit decoder: you hear sound but see no picture. If that happens, close the player and use **Play with Blunt HEVC**.

| App | Works with this decoder? |
| --- | --- |
| Windows Media Player, 64-bit (**Play with Blunt HEVC**) | Yes (tested) |
| Windows Media Player, 32-bit (**Open with**, Start menu) | No; sound only |
| Other 64-bit desktop apps that use Windows Media Foundation | Should work |
| Movies & TV | No |
| The newer Media Player app from the Microsoft Store | No |
| VLC and other players with their own HEVC decoder | Not needed; they play HEVC without it |

**"To play this video, you need a new codec"**: Movies & TV and the newer Media Player only load decoders signed by the Microsoft Store, so they show this message even when this decoder is installed correctly. Reinstalling does not change that. Use **Play with Blunt HEVC** instead.

10-bit and HDR HEVC video is not supported yet and may show wrong colors.

## Build

Open `source\BluntHEVCExtension.sln` from the repository root in Visual Studio, select **Release** and **x64**, then build. The build requires Visual Studio's C++ workload, MSVC v145, and Windows SDK `10.0.26100.0`. FFmpeg development files are included in `Dependencies\FFmpeg`.

The decoder source and FFmpeg components have separate license terms. See `LICENSE` and `THIRD-PARTY-NOTICES.md` in the source repository; the release package includes the corresponding license texts and notices.
