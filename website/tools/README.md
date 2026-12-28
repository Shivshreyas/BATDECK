# BATDECK CAD web assets
The Blender export script imports the exact printable V3 frame and rear stand from the checked-out sibling BATDECK CAD folder `../3d print case/v3`. The display, PCB and ports are simplified envelopes in the original CAD coordinate system, rather than manufacturer artwork. The texture is the native firmware dashboard capture with synthetic data.
 
Run from the site checkout: `blender -b -t 2 --python tools/export-cad.py`. For the lower-polygon Canvas2D compatibility asset: `BATDECK_LITE=1 blender -b -t 2 --python tools/export-cad.py`. Both generated GLB files are tracked. The original printable STLs remain in the BATDECK repo.
 
Three.js 0.188.0 and Archivo Narrow are locally bundled with their license notices. No CAD or firmware runtime data is sent to external services by the website.
