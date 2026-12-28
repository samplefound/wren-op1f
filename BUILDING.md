# Building Wren

On 64-bit Linux, `tools/setup-linux.sh FOLDER` fetches and builds everything needed into a folder of its own: the Blackfin compiler, its simulator, open-field at the commit this was built against, and Found OS. It needs git, gcc, g++, make, bison, flex and the headers of gmp, mpfr and mpc. Then:

    render/versions.sh FOLDER/found-os
    wren/build.sh FOLDER/open-field
    wren/test.sh FOLDER/open-field FOLDER/toolchain FOLDER/simulator

- `render/versions.sh` holds Sus, Color and Flip to Found OS's source.
- `wren/build.sh` writes the pack into `build/`. The same source gives the same bytes as the pack in this repository.
- `wren/test.sh` plays the pack on the computer, compares 6,000 pictures, and runs the Blackfin code in the simulator. With `--break` added, it plants 36 faults and says whether each was caught.

None of these looks for a unit or writes to one.

## Where things are

- `render/render_int.h` is the chord engine in whole numbers, and `versions_int.h` is Sus, Color and Flip.
- `wren/wren.cpp` is the keys, knobs and saving, `arp.h` the arp, `birds.h` the page.
- `wren/art.h` is written by `make_art.mjs` from `mockups/`. Change the drawing there.
- `wren/wren_card.s` is written by open-field's builder.
- Pack code has no floating point, no division by a variable, no memcpy or memset, and small stacks.
