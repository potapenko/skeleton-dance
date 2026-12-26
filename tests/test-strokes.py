"""Small synthetic cases for the stroke diagnostic. No film material required."""
from contextlib import redirect_stdout
from io import StringIO
from types import SimpleNamespace
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from unittest import TestCase, main

sys.path.insert(0, str(Path(__file__).resolve().parent))
from strokes import (ROOT, between, crop_pair, cv, np, questions, regions, report, ridges,
                     save_review, select, transitions)


class StrokeTests(TestCase):
    def setUp(self):
        self.paper = np.full((20, 30), 64, "u1")
        self.paper[9:11, 4:28] = 196
        self.area = (5, 5, 23, 15)

    def test_a_single_step_and_a_gentle_wash_are_quiet(self):
        strip = np.full_like(self.paper, 35)
        strip[:, 8:] = 205
        ramp = np.tile(np.arange(30, dtype="u1")*7, (20, 1))
        for image in (strip, ramp, strip.T, ramp.T):
            high, low = ridges(image)
            self.assertFalse(high.any() or low.any())

    def test_broken_light_and_one_pixel_fringe(self):
        new = self.paper.copy()
        new[9:11, 11:17] = 64
        marks = questions(self.paper, new)
        self.assertEqual(regions(marks["light"], self.area), [(8, (12, 9, 16, 11))])
        self.assertFalse(marks["ink"].any())
        moved = np.roll(self.paper, 1, axis=0)
        self.assertFalse(questions(self.paper, moved)["light"].any())

    def test_identical_faint_crest_and_missing_tip_on_one_exposure(self):
        photo = np.full_like(self.paper, 54)
        photo[8, 13] = 129
        self.assertFalse(questions(photo, photo)["light"].any())
        flat = np.full_like(photo, 54)
        self.assertEqual(regions(questions(photo, flat)["light"], self.area),
                         [(1, (13, 8, 14, 9))])

    def test_two_lines_are_distinct_from_one_broad_band(self):
        pair = self.paper.copy()
        pair[8:13, 4:28] = 210
        pair[10, 4:28] = 30
        joined = pair.copy()
        joined[10, 10:19] = 210
        for q in range(4):
            marks = questions(np.rot90(pair, q), np.rot90(joined, q))
            self.assertEqual(int(marks["ink"].sum()), 7)
            self.assertFalse(marks["light"].any())
        self.assertFalse(questions(pair, pair)["ink"].any())

    def test_diagonal_connectivity_and_crop_origin(self):
        mask = np.eye(20, dtype=bool)
        self.assertEqual(regions(mask, (4, 2, 15, 9)), [(5, (4, 4, 9, 9))])
        with self.assertRaises(ValueError):
            regions(mask, (4, 2, 21, 9))
        with self.assertRaises(ValueError):
            questions(self.paper, self.paper[:10])

    def test_a_repeated_mark_is_resolved_in_camera_time(self):
        plan = SimpleNamespace(anchors=[31, 33, 35, 38, 40])
        unit = SimpleNamespace(first=1, stop=4, start=33, end=40)
        self.assertEqual(select(plan, unit, None), [(33, 1), (35, 2), (38, 3)])
        self.assertEqual(select(plan, unit, (34, 38)), [(35, 2)])
        for interval in ((32, 37), (34, 35), (36, 41), (38, 36)):
            with self.assertRaises(ValueError):
                select(plan, unit, interval)

    def test_the_display_limit_cannot_clear_a_nomination(self):
        rows = [("ink", 1, 30, 10, (0, 3, 1, 4)), ("ink", 7, 32, 11, (1, 2, 8, 3))]
        with redirect_stdout(StringIO()) as log:
            self.assertEqual(report(rows, 1), 3)
            self.assertEqual(report([], None), 0)
        self.assertIn("ink 2 regions on 2 anchors", log.getvalue())
        self.assertIn("ink frame 32", log.getvalue())
        self.assertNotIn("ink frame 30", log.getvalue())

    def test_a_single_intermediate_can_both_lose_an_edge_and_fuse_a_gap(self):
        start = self.paper.copy()
        start[4:8, 16:24] = 215
        start[13:18, 16:24] = 215
        middle = start.copy()
        middle[7:14, 16:24] = 215
        middle[9:11, 6:12] = 62
        marks = between(start, middle, start)
        self.assertTrue(marks["ink"][12, 21])
        self.assertTrue(marks["light"][10, 9])
        for candidate in (start, middle):
            changed = between(start, candidate, middle)
            self.assertFalse(changed["light"].any() or changed["ink"].any())

    def test_intermediate_range_includes_context_but_never_reaches_a_cut(self):
        plan = SimpleNamespace(anchors=[31, 33, 36, 38, 42, 45],
                               shot_slots=[31, 38, 45],
                               boundary=lambda i: "cut" if i == 1 else "join")
        unit = SimpleNamespace(first=1, stop=5, start=33, end=45)
        self.assertEqual(transitions(plan, unit, (34, 35)), [(34, (33, 36))])
        self.assertEqual([t for t, _ in transitions(plan, unit, None)], [34, 35, 39, 40, 41])
        for interval in ((33, 34), (36, 38), (42, 45), (40, 46)):
            with self.assertRaises(ValueError):
                transitions(plan, unit, interval)

    def test_between_sheet_shows_the_two_actual_anchors(self):
        left = np.full_like(self.paper, 12)
        middle = np.full_like(left, 202)
        right = np.full_like(left, 34)
        row = ("ink", 8, 34, (33, 36), (5, 6, 8, 9))
        result = crop_pair(left, middle, row, right)
        self.assertEqual([int(result[-2, x, 0]) for x in (0, 120, 240)], [12, 202, 34])

    def test_registered_views_and_private_writes(self):
        old = np.zeros((54, 98), "u1")
        old[50:52, 60:98] = 210
        new = old.copy()
        new[50:52, 92:98] = 0
        row = ("light", 10, 91, 37, (93, 50, 98, 52))
        result = crop_pair(old, new, row)
        self.assertEqual(result.shape, (210, 1280, 3))
        self.assertEqual([int(result[-9, x, 0]) for x in (319, 639, 959)], [210, 0, 105])
        with self.assertRaises(ValueError):
            save_review(ROOT/"private.png", result)
        with TemporaryDirectory() as base:
            path = Path(base)/"review.png"
            save_review(path, result)
            self.assertTrue(np.array_equal(cv.imread(str(path)), result))
            with self.assertRaises(FileExistsError):
                save_review(path, result)


if __name__ == "__main__":
    main()
