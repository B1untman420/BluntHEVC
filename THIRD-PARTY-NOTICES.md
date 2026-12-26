# Third-party notices

The Media Foundation transform is based on Asaf Kave's FFmpegMFT project:
https://github.com/asafk/FFmpegMFT
Its source is distributed under GNU LGPL version 3. The full license is included as Blunt-Source-LICENSE.txt in the dist package.

The decoder dynamically links FFmpeg 6.1.3 shared libraries from this LGPL shared build:
https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases/download/autobuild-2025-08-31-13-00/ffmpeg-n6.1.3-win64-lgpl-shared-6.1.zip
The FFmpeg 6.1.3 source archive is included at third_party/source/ffmpeg-6.1.3.tar.xz and is available from:
https://ffmpeg.org/releases/ffmpeg-6.1.3.tar.xz
SHA-256: BC5F1E4A4D283A6492354684EE1124129C52293BCFC6A9169193539FBECE3487
The FFmpeg license text is included as FFmpeg-LICENSE.txt in the dist package.

The package contains avcodec-60.dll, avutil-58.dll, and swresample-4.dll. Windows Media Foundation and DirectX interfaces are provided by Windows.
