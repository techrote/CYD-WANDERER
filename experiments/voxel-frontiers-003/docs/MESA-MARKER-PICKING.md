# Relay Mesa: selecting what is visible

Ordinary single-contact picking now includes the rendered relay, archive and
rover silhouettes. A visible relay diamond selects the relay's actual support
cell. A nearer terrain face continues to block selection. Movement still obeys
the existing height, collision and ramp rules; selecting a distant relay does
not invent a route through walls or water.

The initial investigation reproduced the defect at all seven visible relay-head
centres in the four opening scenes. For example, the first Relay Mesa tower at
cell (6,8) appeared at pixel (140,125), but the old terrain-only picker selected
cell (4,6) behind its diamond. This was a visual input mismatch, not a change in
the physical route graph.

The corrected picker walks the existing painter order backwards. It uses the
actual one-pixel object painter to identify object coverage, then applies the
retained terrain-top and foreground-face tests. Sampling with two distinct
initial pixel values detects writes independently of palette choices. No ID
image, allocation or persistent storage is added. Hosted Isometric storage
remains 10,512 bytes; final target receipts supply compiled ESP32 measurements.

The original `pick()` remains available as the terrain geometry oracle.
`pickTarget()` represents the visible ordinary target. All original polygon,
collision, renderer and campaign tests remain active. The 003 pointer pilot now
checks `pickTarget()` when selecting an unobscured road pixel; an initial Crown
failure showed that the old pilot had deliberately selected road behind a tower
glyph. Its physical waypoint route remains unchanged, and the immutable 002
source and reference files remain intact.

`test_marker_picking.cpp` independently reads actual rendered marker colours at
known projected site centres while traversing all four retained routes. Its
first run checked 34 frames, 76 uniquely visible marker centres, 543 corrected
drawn pixels and 16 genuine single-contact survey actions. Both keyboard and
single-contact complete campaigns still pass with zero collisions. These are
native software witnesses; physical touchscreen acceptance remains unrun.
