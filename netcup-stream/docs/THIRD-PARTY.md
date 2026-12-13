# Components and provenance

The browser player includes [hls.js](https://github.com/video-dev/hls.js) 1.7.5. Both JavaScript files served by the site are local to the same origin. Playback needs no third-party CDN.

| File | Source |
|---|---|
| [player/hls.min.js](../player/hls.min.js) | Unmodified `package/dist/hls.min.js` from the [1.7.5 npm tarball](https://registry.npmjs.org/hls.js/-/hls.js-1.7.5.tgz) |
| [player/hls-license.txt](../player/hls-license.txt) | Upstream `package/LICENSE` with Dailymotion and Brightcove notices |
| [Apache-2.0.txt](Apache-2.0.txt) | [Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0.txt) |

The JavaScript file has SHA-256 `99a4302fc2142d36c221ab34a88a0804efe1f4670b4420da8e2a712f4f77d85a`. The npm distribution integrity value checked at installation was `sha512-QeE7+eC4fQ5LoeUbfg86tf6M5Nr9LMPMtRCRN42SsKM7AAKGjNULFFlWfKlNZDtBbFBmwQ8VM/pKIcx7TvNE5g==`.

The application invokes the locally installed [FFmpeg tools](https://ffmpeg.org/download.html), including an encoder build with libx264. It uses Windows OpenSSH and the .NET Framework compiler. The server uses Debian's Python standard library, SQLite, OpenSSH and systemd alongside Caddy. Those tools and binary distributions are external prerequisites. The parent repository's AMD HIP renderer and its runtime are independent of this streaming package.
