# Pinned linuxdeploy tools

Packaging scripts and the Release workflow use fixed linuxdeploy releases
(not the mutable `continuous` tag) and verify SHA-256 checksums.

| Tool | Release | SHA-256 file |
| --- | --- | --- |
| linuxdeploy | `1-alpha-20251107-1` | `linuxdeploy.sha256` |
| linuxdeploy-plugin-qt | `1-alpha-20250213-1` | `linuxdeploy.sha256` |

Download example:

```bash
mkdir -p dist
curl -L -o dist/linuxdeploy-x86_64.AppImage \
  https://github.com/linuxdeploy/linuxdeploy/releases/download/1-alpha-20251107-1/linuxdeploy-x86_64.AppImage
curl -L -o dist/linuxdeploy-plugin-qt-x86_64.AppImage \
  https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/1-alpha-20250213-1/linuxdeploy-plugin-qt-x86_64.AppImage
chmod +x dist/linuxdeploy*.AppImage
(cd dist && sha256sum -c ../tools/linuxdeploy.sha256)
```
