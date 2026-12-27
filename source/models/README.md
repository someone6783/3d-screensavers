# Fish from photographs

`baked` holds the fish that the Realistic and Ultra settings draw. The build puts them into the programs, so nothing here has to run to build a scene. [CREDITS.md](../../CREDITS.md) lists where each one came from and its licence.

To change one or add another, set up the tools once, from the top folder:

```sh
python3 -m venv source/build/models/venv
source/build/models/venv/bin/pip install numpy scipy pillow pymeshlab
```

Then:

```sh
source/models/run fetch 3ca7ca            # download a scan by the start of its Sketchfab id
source/models/run bake --look sardine     # prepare it, with pictures to check in source/build/models/look
source/models/run bake sardine            # the four standard meshes and their skins
source/models/run bake --ultra sardine    # the extra close-up mesh and skin
```

`models.json` names each fish and says how to treat it: which scan, the size of its texture, the number of triangles in each of the four levels of detail, where the eye is, and how to close an open mouth. `bake.py` stands the scan up along the fish frame, works out which parts are fins and how they hinge, simplifies it, and repaints the photographs onto a new, compact texture. `order.py` sorts the triangles so that graphics cards draw them quickly.

Each `NAME.scan` goes with a `NAME.ultra.scan`. Rebuild both after changing the pose, fins or eye. Only Ultra loads the companion, which carries up to 25,000 triangles for larger fish or 12,000 for small ones. The DXT1 colour map is normally 1152 or 576 texels across. The `ultra` and `down` fields override the width and the factor by which to reduce it for the BC5 normal map. Both widths must be multiples of four.

`ultra.py` projects the original scan's normals onto the new mesh's texture axes, with a little extra relief from fine markings in the photographs. The shader follows those axes as the body bends and the fins turn. During the last change of mesh the two models share the pixels of the fish.

In a scene, `SCAN(id,"file")` brings a fish in, and `spec.scan` and `spec.look` give it to a species. `ScanLook` in [scans.hpp](../scenes/scans.hpp) sets how bright, colourful and shiny it is.
