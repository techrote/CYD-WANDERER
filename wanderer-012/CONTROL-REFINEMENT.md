# Accurate fine steering with preserved ownership

At turn setting 49 and sensitivity 50%, logical landscape contact (169,120) requests steering 10. The adjusted rate is 5. 011 evaluates `5 * 49 / 256` on each simulation tick, truncating to zero forever even though the contact is outside the deliberate dead zone.

012 carries the fractional remainder. Over 600 simulation ticks the independent integral gives 574 whole heading units, about 3.15 degrees. A native ordinary-App test sets MENU controls and observes exactly this delta with a stationary player; an opposite hold returns to the starting heading. Fresh hosted qualification binds this test to the reconstructed published source. Ten physical seconds need not contain 600 simulation ticks under load.

## Ordinary-control reproduction

Choose Forest, open MENU, tap the left side of TURN SPEED three times to reach minimum, and left SENSITIVITY twice to reach 50%. Return. While stopped, hold just right of the central dead zone, at native logical (169,120), for about ten seconds; release. Compare heading in 011 and 012. The visible heading may round small changes; live engineering diagnostics preserve the underlying value.

A real panel may map a few pixels differently. If uncertain, retain the mapped coordinates rather than classifying a missed pixel as failure.

## Bounds and lifecycle

The signed remainder stays within -255..255; maximum intermediate magnitude is 150,783, within int32. The simulation owns integration, independently of render cadence. Deliberate release clears fractional turn intent while retaining cruise. Cancellation and STOP clear motion. Zero steering and opposite-direction acquisition clear the remainder, preventing a delayed impulse in a later gesture.

The independent 64-bit integral oracle covers both scene orientation signs, ten signed steering values, three sensitivities and three turn settings, each for 12,000 ticks: 180 cases and 2,160,000 ticks. The App test covers actual settings taps, the minimum-rate contact, release, opposite steering, cancellation and dead-zone recovery. Full-rate integer turns retain their old result.

This adds one bounded integer to course state, with no queue, image buffer, task or allocation. It does not establish the cause of the historical 010 physical complaint.
