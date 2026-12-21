# The Skeleton Dance

**A C++17 animation study by PlayPhrase.me, built with FrameRevival.**

One cat grins. The other swings its paws. Neither looks down when a pair
of fingers curls over the stone between them. The timing of that glance
matters as much as the shape of a skull.

This repository follows the 1929 film from its opening card to its final
chord. Start with [the scene notes](story.md). They describe the action,
the sound, a possible reading and the details an animator needs to keep.
The working example recreates eight seconds of the encounter at 60 fps.
It includes the camera, set, cast, movement and lighting.

| Explore | Start here |
| --- | --- |
| Why the smile disappears | [The eight beats](story.md#eight-second-study) |
| How the cats move | [Paws and expressions](films/skeleton-dance/cat.hpp) and [the repeated arch](films/skeleton-dance/spring.hpp) |
| What happens between two drawings | [Exposure clock](engine/clock.hpp) and [motion curves](engine/scene.hpp) |
| How to check a missing ear | [Comparison method](engine/readme.md) and [regression tests](tests/test-editorial.py) |

## Play the eight-second performance

The two cats, visitor, wind, stone, trees, light and choreography run
entirely from C++ source. No reference video is needed for this part.

On a Unix-like machine with C++17, make, pkg-config and Cairo installed,
start in this directory. The optional movie step needs Python 3.11 or
later and an FFmpeg build with libx264. Keep a single build job.

```sh
make check
make still
make movie
```

The checks exercise holds, actor isolation, openings, light, ears, eyes,
contact and finger timing. The still is `build/profile.png` at frame 128.
The silent performance is `build/cats.mp4`, 976 × 720 at 60 fps. The
build refuses to overwrite a movie or still. Use `make BUILD=take2 still`
for a new pass. Allow 2 GiB of temporary space for the eight-second movie.

## Follow the evidence

- [Restoration comes first](agents.md#restoration-comes-first)
- [Rules for this project](docs/specs/readme.md)
- [The eight-second stage and the production print](films/skeleton-dance/readme.md)
- [Technical workflow](engine/readme.md)
- [Shot review](docs/editorial.md)
- [How to take over a scene](docs/handoff.md)
- [Authoring data](films/skeleton-dance/story.json)
- [Measured controls](films/skeleton-dance/review.json)

For the automated camera comparisons install the versions in
`requirements.txt` in a private environment. Run `make checks PYTHON=/path/to/python`.
Comparison with the historical film requires the exact privately supplied
source. In this project `.local/source.webm` is the default input. Other
production steps can also require previous prints and an audio reference.
A full-film plan or an assignment is not a completed animation.

## Scope of the package

This repository contains source and documentation. It excludes reference footage,
recordings, prior renders, sessions, generated drawing data, personal paths,
other films and the production workspace history. No license has been
selected for this project. The film, recording and project have separate
provenance. Colour, light and the shapes between photographed exposures
are interpretations. The camera grid is 488 × 360 and cue numbers start
at zero.
