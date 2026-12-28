# BATDECK website

[Live website](https://batdeck-command-center.frizzyember8192.chatgpt.site)

The source for the interactive product showcase: actual V3 printable CAD meshes converted to GLB, a scroll-controlled camera, an exploded view, a lightweight Canvas2D fallback, and the native UI preview. The electronics envelopes are illustrative. The page does not interact with a PC.

## Run locally

From this directory, use Node.js and Python:

```sh
npm install
npm run serve
```

Open http://localhost:4173. The install prepares local, pinned Three.js modules; no API key or online CDN is needed at runtime. The actual CAD assets and font are included; see `tools/README.md` for regeneration and the bundled license notices.
