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
```

`models.json` names each fish and says how to treat it: which scan, the size of its texture, the number of triangles in each of the four levels of detail, where the eye is, and how to close an open mouth. `bake.py` stands the scan up along the fish frame, works out which parts are fins and how they hinge, simplifies it, and repaints the photographs onto a new, compact texture. `order.py` sorts the triangles so that graphics cards draw them quickly.

In a scene, `SCAN(id,"file")` brings a fish in, and `spec.scan` and `spec.look` give it to a species. `ScanLook` in [scans.hpp](../scenes/scans.hpp) sets how bright, colourful and shiny it is.
