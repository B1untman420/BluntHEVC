# Blunt HEVC Extension

Blunt HEVC Extension is a 64-bit Windows Media Foundation Transform (MFT) that advertises HEVC video input and decodes through FFmpeg 6.1.3. It is intended for applications that discover and use Media Foundation transforms.

An application with its own codec or media framework may not use this decoder. Installing it does not guarantee that every application will select it or that every HEVC stream will play.

## Install

1. Open the repository's **Releases** page and download `BluntHEVC-x64.zip`.
2. Extract the complete ZIP to a folder. Keep the decoder DLL and all three FFmpeg DLLs together.
3. Right-click `Install&Uninstall.bat`, choose **Run as administrator**, then choose **1. Install**.

To remove it, run the same batch file as administrator and choose **2. Uninstall**. The installer registers the decoder for Windows Media Foundation and places its files under `%ProgramFiles%\Blunt HEVC Extension`.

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

## Build from source

### Requirements

- 64-bit Windows
- Visual Studio with the **Desktop development with C++** workload
- MSVC v145 and Windows SDK `10.0.26100.0`
- The included FFmpeg 6.1.3 development files in `Dependencies\FFmpeg`

The FFmpeg headers, import libraries, and runtime DLLs needed by this project are included in the repository. No separate FFmpeg download is needed to build the checked-in project.

### Build steps

1. Open `source\BluntHEVCExtension.sln` in Visual Studio.
2. Select **Release** and **x64**.
3. Build the solution.
4. The build stages the installable files in `dist\BluntHEVC-x64`.
5. To install that build, run `source\Install&Uninstall.bat` as administrator and choose **1. Install**.

From a Visual Studio Developer PowerShell opened at the repository root, the equivalent command is:

```powershell
msbuild .\source\BluntHEVCExtension.sln /m /p:Configuration=Release /p:Platform=x64
```

## Repository contents

| Path | Contents |
| --- | --- |
| `source/` | Visual Studio solution, decoder source, and `Install&Uninstall.bat` |
| `Dependencies/FFmpeg/` | FFmpeg headers, import libraries, and runtime DLLs used by the build |
| `third_party/source/ffmpeg-6.1.3.tar.xz` | FFmpeg 6.1.3 source archive; its SHA-256 is recorded in `THIRD-PARTY-NOTICES.md` |
| `dist/` | Generated release package; created by the Release x64 build and ignored by Git |
| `LICENSE` | LGPL v3 license text for the decoder source base |
| `THIRD-PARTY-NOTICES.md` | Upstream project, FFmpeg version, source, and license details |

## Licensing and third-party software

The decoder source is based on Asaf Kave's FFmpegMFT project and is distributed under LGPL v3. The decoder dynamically links the included LGPL shared FFmpeg libraries. The source archive and license texts are included with this project. Read [`LICENSE`](LICENSE) and [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md) before redistributing modified or packaged copies.
