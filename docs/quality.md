# Picture preflight

Use a bounded sample of a local work or supplied source. The command prints
scalar measurements and does not write pictures, poses or a new version.
It is a diagnostic under P2. It cannot establish
that two drawings match or prove that an artist intended a hold.

```sh
python3 -B repertoire/quality.py "$HOME/Movies/FrameRevival/Clockwork/Before-the-Sixth-Bell-Final-60fps.mp4" --start 159.75 --seconds 4 --shots clockwork/film.json
```

- Compare the same time range, scale and cut list across passes.
- The presentation timestamps come from decoded frames. Intervals above 1.5
  times the median are marked for review. A variable frame rate can be valid.
- The luma range between the 5th and 95th percentiles describes contrast
  in a 160 × 90 grayscale observation. Review a low range against the source.
  Preserve deliberate fades, fog, ink shadows and highlights.
- A repeated observation is a potential hold. Inspect the original frames
  before concluding that a drawing or an action is missing.
- Motion differences are mean absolute luma changes in 8-bit units.
  Compare the median, 95th percentile and largest step. Exclude known cuts.
  Check the performance by eye before interpreting a smaller value as better.
- Use this on selected phrases. Full movie decoding remains a separate check.
