# Opening card and storm

This scene owns film frames 0 through 1123. The projector supplies the
60 Hz clock and original exposure number. The cut at 1124 belongs to the
eyes. The last three exposures here are light fields.

For another shot, use the [title, gradient and motion review](restoration-lessons.md).
It pairs the failure cases with checks to run on the encoded picture.

## Drawing

[The player](program.hpp) paints the inset card, staff, lettering and
quoted name separately. [The name](name.hpp) has its own exposure curve
and registration on the second plate. [The music](music.hpp) has two
different clefs with note tails, five curved lines and a pair of upright
bars at each end. [The credits](credits.hpp) use [hand-drawn capitals](capitals.hpp)
with individual boxes, a cursive lower-case line and a separate curved
recording mark. The lettering requires no fonts.

The [storm](storm.hpp) holds whole fields on the original exposures.
[The short and first extended strikes](lightning.hpp) precede three
[returns of the full tree](forks.hpp) and a different last strike.
The bright fields on drawings 431 and 439 retain faint hooks. Every
other light field covers the channels completely. The discharge uses
a drawing board twice the camera grid. Knots carry the changing light
along an arm. A branch can end in open air or leave the frame.

[Background light](gradient.hpp) evaluates the card wash and storm sky
in floating point before applying the lettering or lightning. The
highlights have smooth shoulders. A fixed spatial dither distributes the
last rounding step over neighbouring colours at both pixel and chroma
resolution. It does not vary with the frame number. Black pauses bypass
the wash entirely.

The supplied film establishes the spelling, placement, openings, timing,
field order and visible paths. The outlines and individual curves are
authored in C++. The spacing inside very small type, strength of faint
or interrupted tips, steady registration during holds, colour and
falloff of the light involve interpretation. The engine reads no
photographs, measured drawing files, glyph libraries or previous print
to draw the scene. No projector command opens an audio session.

## Rebuild

Use the private assignment and the exact previous print named by
[the controls](review.json). Follow the [engine procedure](../../../../engine/readme.md)
from the project root. Set `PACKET`, `WORK` and `P` to the assigned
packet, private production directory and Python interpreter. Use one
bounded CPU process on the production Mac. Check memory and disk before
starting. Keep the same series across passes and use a different scratch
folder after any drawing change.

```sh
set -eu
umask 077
SOURCE="$PACKET/../source.webm"
FIRST="$WORK/baselines/w01.mp4"
SERIES="$WORK/takes/w01"
timeout 160 "$P" -B engine/workflow.py --source "$SOURCE" check-packet w01 --packet "$PACKET"
timeout 120 "$P" -B engine/workflow.py --source "$SOURCE" story w01
timeout 2400 "$P" -B engine/workflow.py --source "$SOURCE" cycle w01 \
    --series "$SERIES" --packet "$PACKET" --baseline "$FIRST" --block 24
```

To inspect a component, pass an `overture::Layers` selection to the
player constructor. Set `flat` for monochrome. Turn off `music`,
`credits`, `title` and `lightning` to see the set and staff alone.
Turn off `staff` to isolate the unmarked card.

Read the case sheets, the neighbouring exposures, and the actual silent
movie against the reference with sound. Check both lines of small
credits, each gap in the letters, both stages of the dissolve and the
brief traces on bright fields. Keep the comparison and observations
private. Run the additional [ink check](check-ink.py) on both the
earlier print and the candidate. It checks 54 distinct enclosed spaces
on the readable card, four on the isolated name, the staff across three
columns, the six letters of SYSTEM and the local bolt cores. A missing
branch in the earlier print must fail. The comparison uses the actual
print resolution and works with the packet verified above.

```sh
timeout 160 "$P" -B films/skeleton-dance/windows/w01/check-ink.py "$PACKET" "$MOVIE"
```

Set `MOVIE` to `FIRST` and then to the numbered pass's `print/picture.mp4`.
For native prints also run the [gradient check](check-gradients.py) on
the stepped take and its replacement. It measures long changes between
nearby rows of unmarked colour and checks the right edge across the
return of the light. Inspect the same regions at normal and native size.
The check cannot predict colour conversion or scaling in every player.

```sh
timeout 160 "$P" -B films/skeleton-dance/windows/w01/check-gradients.py "$MOVIE"
```

On a shared Mac run both checks through the production CPU reservation
like other local analysis. Record any uncertainty in the faintest
credits. Complete the contributor sheet only after viewing and repeat
the cycle on any failed check. Then run

```sh
timeout 180 "$P" -B engine/workflow.py --source "$SOURCE" verify w01 --series "$SERIES"
```

The assembly owner checks the cut against the incoming print.
