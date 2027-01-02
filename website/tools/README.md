# BATDECK web studio assets

Original V3 printable CAD source is in ../3d print case/v3. The stored source-cad.glb is the original exact enclosure with simplified display and electronics envelopes. Use Blender to regenerate from the STLs:

    blender -b -t 2 --python tools/export-cad.py

Then run:

    python tools/make-finish-models.py

This produces the ivory and graphite web assets while retaining original mesh geometry and native dashboard texture. The X-ray circuitry and thermal visualization are illustrative. The CSS and renderer were adapted from Dioramas Velocity Lab (MIT); license is retained in the website and in public output.
