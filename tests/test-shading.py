"""Synthetic checks for lighting continuity. No film input is required."""
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import sys
from types import SimpleNamespace
from unittest import TestCase, main

sys.path.insert(0, str(Path(__file__).resolve().parent))
from shading import SCALE, assess, bridges, changes, interiors, np, regions, report, series


def clock():
    types = ["opening", "join", "cut", "join", "end"]
    return SimpleNamespace(handoffs={12: {}, 33: {}}, shot_slots=[0, 12, 21, 45, 66],
                           boundary=lambda i: types[i], data={"frames": 66})


class ShadingTests(TestCase):
    def setUp(self):
        self.dark = np.full((36*SCALE, 48*SCALE, 3), (46, 16, 11), dtype="u1")
        self.ivory = self.dark.copy()
        self.ivory[10:94, 25:102] = (175, 206, 221)
        self.box = (0, 0, 48, 36)

    def compare(self, a, b):
        values = series([a]*3 + [b]*3, [self.box])
        with redirect_stdout(StringIO()) as out:
            questions = report(12, values)
        return questions, out.getvalue(), values["ivory", self.box]

    def test_union_keeps_an_internal_join_and_excludes_a_cut(self):
        self.assertEqual(list(bridges(clock(), [])), [12, 33, 45])
        self.assertEqual(list(bridges(clock(), [45, 12, 12])), [12, 45])
        for selected in ([21], [0], [46], [66]):
            with self.assertRaises(ValueError):
                list(bridges(clock(), selected))

    def test_refuse_an_approach_across_another_cut(self):
        plan = clock()
        plan.handoffs[22] = {}
        with self.assertRaises(ValueError):
            list(bridges(plan, [22]))

    def test_ink_and_a_moving_silhouette_do_not_fake_a_change(self):
        moved = np.roll(self.ivory, 21, axis=1)
        moved[:, 60:66] = self.dark[:, 60:66]
        count, _, samples = self.compare(self.ivory, moved)
        self.assertEqual(count, 0)
        self.assertEqual(assess(samples)[0], 0)

    def test_step_is_retained_with_sign_and_temporal_context(self):
        lit = self.ivory.copy()
        lit[10:94, 25:102] += 21
        count, text, readings = self.compare(self.ivory, lit)
        self.assertEqual(count, 1)
        self.assertIn("ivory review", text)
        self.assertEqual([round(a[0]) for a in readings], [0, 0, 21, 0, 0])
        self.assertAlmostEqual(self.compare(lit, self.ivory)[2][2][0], -21)

    def test_colour_change_can_hide_at_constant_luma(self):
        cold = self.ivory.copy()
        cold[10:94, 25:102] = (195, 204, 221)
        count, _, readings = self.compare(self.ivory, cold)
        self.assertLess(abs(readings[2][0]), .05)
        self.assertEqual(readings[2][1], -20)
        self.assertEqual(count, 1)

    def test_unrelated_surfaces_and_empty_support_are_not_zero_values(self):
        count, text, readings = self.compare(self.ivory, self.dark)
        self.assertIsNone(assess(readings))
        self.assertIn("ivory no common sample", text)
        self.assertEqual(count, 0)
        self.assertIsNone(changes(self.dark, self.dark, np.zeros(self.dark.shape[:2], bool)))

    def test_no_common_support_leaves_the_review_open(self):
        sky = np.full_like(self.dark, (144, 98, 46))
        count, result, _ = self.compare(self.dark, sky)
        self.assertEqual(count, 1)
        self.assertIn("review the uncovered area", result)

    def test_no_confusion_between_blue_ground_and_ink(self):
        blue = np.full_like(self.dark, (135, 101, 56))
        a, b, c = interiors(blue)
        self.assertTrue(b.any() and not (a.any() or c.any()))
        count, result, _ = self.compare(blue, blue+15)
        self.assertEqual(count, 1)
        self.assertIn("cool review", result)
        self.assertIn("shadow review", self.compare(self.dark, self.dark+12)[1])

    def test_boxes_partition_the_camera_without_gaps(self):
        grid = (59, 41)
        mask = np.zeros(grid[::-1])
        for x, y, u, v in regions(grid, None):
            mask[y:v, x:u] += 1
        self.assertTrue((mask == 1).all())
        self.assertEqual(regions(grid, self.box), [self.box])
        for invalid in [(-1, 0, 4, 5), (0, 3, 0, 4), (0, 0, 60, 39)]:
            with self.assertRaises(ValueError):
                regions(grid, invalid)

    def test_one_frame_flare_is_visible_in_both_directions(self):
        light = self.ivory.copy()
        light[10:94, 25:102] += 12
        values = series([self.ivory]*3 + [light] + [self.ivory]*2, [self.box])
        row = values["ivory", self.box]
        self.assertGreater(assess(row)[0], 1)
        self.assertEqual([round(a[0]) for a in row], [0, 0, 12, -12, 0])

    def test_complete_sequence_and_fixed_camera_required(self):
        with self.assertRaises(ValueError):
            series([self.dark]*5, [self.box])
        with self.assertRaises(ValueError):
            series([self.dark]*5 + [self.dark[1:]], [self.box])


if __name__ == "__main__":
    main()
