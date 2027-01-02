# BATDECK Design Lab

[GitHub Pages](https://shivshreyas.github.io/BATDECK/)

An interactive product showcase based on the MIT-licensed Dioramas Velocity Lab example. The white studio, scroll camera and refractive lens render actual V3 printable enclosure geometry with distinct ivory and graphite materials. X-ray circuitry and thermal colours are illustrative; the native firmware simulator sends no PC commands.

## Run
Requires Node 22.12+ and Python 3.

    npm ci --ignore-scripts
    npm test
    npm run build
    npm run serve

Open http://127.0.0.1:4173. The relative Vite base supports GitHub Pages project subpaths. No paid API keys or backend needed. Fonts may load from Google Fonts.

## Publish
GitHub Pages deploys the root of the gh-pages branch, containing only the built website. To publish an updated main-branch website, rebuild dist, commit the source and dist changes, then run from the repository root:

    git subtree push --prefix=website/dist origin gh-pages

See public/THIRD_PARTY_NOTICES.md and the included Dioramas license. Original print meshes, firmware, host app and prior site remain preserved in Git history.
