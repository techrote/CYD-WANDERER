# Reproducible implementation examples

These examples refer to the independent surface renderer, which has **measured
visual differences** at some silhouette/depth ties. They are not a proof of
pixel equivalence to the DDA renderer. The production math is in
[`mesh_raster.hpp`](../../voxel-frontiers-003/cavern/mesh_raster.hpp) and
[`mesh_backend.inc`](../../voxel-frontiers-003/cavern/mesh_backend.inc). No
external implementation was copied.

## Projection retains full steering and pitch

The existing camera supplies heading sine/cosine `sh/ch` and pitch sine/cosine
`sp/cp`. For a world point relative to the camera, the native path evaluates:

```cpp
float horizontalForward = sh * point.x + ch * point.z;
mesh::V cameraPoint{
    ch * point.x - sh * point.z,
    cp * point.y - sp * horizontalForward,
    cp * horizontalForward + sp * point.y
};
// After clipping, 4-bit subpixel coordinates:
auto screen = mesh::project(cameraPoint, 220.f, 160.f, 120.f);
```

There is no yaw table, restricted pitch, one-floor assumption, or replacement
collision/movement controller. The same ray corresponding to a native pixel
center is reconstructed for the selected surface's original material shader.
The original draw limit is a ray parameter/forward distance, not Euclidean
length; the clipping/depth tests use that same convention.

## Near-plane clipping prevents division through the camera

A convex polygon is clipped against `dot(n,p)+offset >= 0`. If an edge changes
side, its intersection parameter is `da/(da-db)`. For the production near plane:

```cpp
mesh::clip(polygon, {0, 0, 1}, -0.0001f);
// Also clip against the draw limit and four view-frustum planes.
// Project only the resulting positive-depth vertices.
```

The small near distance is a numeric policy of this approximate path. It is
not claimed equivalent to every reference-ray epsilon. The math test includes
straddling, behind, and exactly coplanar polygons; the actual renderer test
includes legal near-wall poses and separately labelled numerical near-plane
poses. A fixed 12-vertex polygon buffer returns failure if it would overflow.

## Shared-edge ownership and the failed first version

The integer edge function is the oriented cross product. A nominal triangle
owns a zero edge only if it is a top/left edge. Two triangles covering a quad
therefore give each interior pixel center one owner. The implementation is an
original form of the mathematics in [Pineda, 1988](https://people.csail.mit.edu/ericchan/bib/pdf/p17-pineda.pdf).

```cpp
mesh::Screen a{0,0}, b{320*16,0}, c{320*16,240*16}, d{0,240*16};
auto record = [&](unsigned x, unsigned y, float q, bool boundary) {
    ++owners[y*320+x];
};
mesh::triangle(a,b,c,0,240,1.f,0.f,0.f,record);
mesh::triangle(a,c,d,0,240,1.f,0.f,0.f,record);
```

This rule alone did **not** close the first renderer's greedy T-junction cracks.
Independent rounded endpoints could disagree by a subpixel. The retained
initial failure CSV records real holes. The current renderer conservatively
expands candidate edge coverage and checks the original continuous world face
inside the boundary band. The property test checks 1,500 random/thin triangles
and 5,599,667 true covered pixel centers; that finite test found no candidate
miss. Continuous-face validation still uses a 0.00002-cell tolerance, and the
registered comparisons retain the resulting extra boundary hits.

## Floors, ceilings and stacked overlap use the same depth rule

The eight-row stripe stores one floating reciprocal forward depth and one
16-bit face id per pixel. A polygon's reciprocal depth is affine in screen
space, derived from the original world plane, rather than inferred from rounded
vertices. Nearer positive depth wins:

```cpp
if (q > stripeDepth[i] && q >= 1.f / drawLimit) {
    stripeDepth[i] = q;
    stripeFace[i] = faceId;
}
```

A ceiling, a lower-room floor, and an upper passage compete independently at
each pixel. The shared `stackedFixture` places a real separating slab at y=4,
an upper roof, an open stairwell and shaped pillars in the authoritative grid.
Lower and upper cameras, pitch +/-0.6, all geometry modes, and near-diagonal
headings use that same fixture. A single floor/ceiling height per horizontal
location would lose this overlap; this depth-buffered representation retains
it.

Exactly equal q retains the earlier face. Reversing face submission found no
RGB change in the finite stacked adversary set, but changed 13 adjacent
coplanar hit-cell X labels (at most one per pose). Material, face axis, depth,
diagonal flag and RGB remained equal. This counterexample prevents an exact
first-hit-equivalence claim, even where an image looks unchanged.

## Joined worker lifetime is part of the example

Rasterization finishes before either shader task reads `stripeFace`. Each
four-row quantum gives the caller and the existing worker disjoint rows. The
source camera, palette, faces and corner-light cache remain read-only. The
callback neither allocates nor touches shared counters. Only after the existing
synchronous executor joins does the caller reduce counts, poll touch, and allow
conversion/retirement of the strip.

`test_mesh_threads.cpp` exercises a persistent real host worker, both supported
quanta, scene/save mutation fences and retired rows. This is concurrency
qualification, not an ESP 32 emulator. The inherited target executor and driver
still contain indefinite waits; bounded recovery remains an explicit HOLD gate.
