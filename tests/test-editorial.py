"""Offline editorial regressions. No picture, audio or display required."""
import copy
from pathlib import Path
from types import SimpleNamespace
from tempfile import TemporaryDirectory
import re
import sys
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "engine"))
from assembly import Piece, ordered, reviewed_parts
from editorial import validate_spec, expand_checks, observation
from media import media_slot
from measure import np, measure, mask, overlap
from screening import local_error, nominations, check_coverage
from story import control_frames, validate_score, verify_links
from units import DEFAULT, Plan, Unit, read, strict_dict, within, outside


class DetailTests(unittest.TestCase):
    def setUp(self):
        self.s = np.full((72, 92), 190, np.uint8)
        self.s[20:55, 23:61] = 23
        self.s[26:37, 47:52] = 238
        self.s[16:23, 29:34] = 23
        self.s[52:64, 24:32] = self.s[52:64, 34:42] = 23
        self.rule = dict(box=[0, 0, 92, 72], kind="shape", material="dark",
                         levels=[74, 58], min_iou=.90, max_edge=3)

    def fact(self, new, **change):
        return measure(self.s, new, dict(self.rule, **change))

    def test_cropped_ear_cannot_hide_behind_high_global_overlap(self):
        new = self.s.copy()
        new[16:20] = 190
        self.assertTrue(self.fact(new)[1])
        data, ok = self.fact(new, box=[24, 12, 40, 25], kind="tip", side="top", max_distance=1)
        self.assertFalse(ok)
        self.assertEqual(data["print"][1]-data["source"][1], 4)
        self.assertAlmostEqual(data["distance_px"], (4**2+.5**2)**.5, places=3)
        peak, (x, y) = local_error(self.s < 74, new < 58)
        self.assertGreater(peak, 0)
        self.assertTrue(22 <= x <= 38 and 10 <= y <= 24)

    def test_single_hole_can_move_or_disappear(self):
        new = self.s.copy()
        new[26:37, 47:52] = 23
        options = dict(box=[40, 22, 60, 47], kind="centre", material="light",
                       levels=[213, 213], largest=True, max_distance=1, area_ratio=[.88, 1.12])
        self.assertFalse(self.fact(new, **options)[1])
        new[26:37, 50:55] = 238
        self.assertAlmostEqual(self.fact(new, **options)[0]["distance_px"], 3)
        self.assertFalse(self.fact(new, **options)[1])
        self.assertTrue(self.fact(self.s, **options)[1])

    def test_joined_feet_and_disconnected_ink(self):
        new = self.s.copy()
        new[56:61, 31:35] = 23
        band = dict(box=[21, 59, 46, 60], kind="bands", min_width=2, count=2, max_distance=1)
        self.assertTrue(self.fact(self.s, **band)[1])
        self.assertFalse(self.fact(new, **band)[1])
        connection = dict(kind="connected", points=[[26, 42], [26, 59]])
        new[50, :] = 190
        self.assertTrue(self.fact(self.s, **connection)[1])
        self.assertFalse(self.fact(new, **connection)[1])

    def test_quiet_cheek_is_not_a_smile(self):
        new = self.s.copy()
        new[43, 38:55] = 101
        self.assertFalse(self.fact(new, kind="quiet", box=[35, 39, 56, 49], max_span=12)[1])

    def test_disappearance_between_two_correct_drawings(self):
        control = dict(kind="visibility", interval=[12, 15], box=[40, 22, 60, 47],
                       material="light", levels=[211, 211], area=[40, 65], largest=True)
        frames = [self.s.copy() for _ in control_frames(control)]
        frames[1][26:37, 47:52] = 23
        self.assertEqual([self.fact(img, **control)[1] for img in frames], [True, False, True])
        with self.assertRaises(ValueError):
            control_frames(dict(control, frames=[12, 14]))

    def test_colour_change_between_probes(self):
        # Same colour gradient at either end, but a new warm patch in between.
        art = np.full((72, 92, 3), 220, np.uint8)
        v = dict(box=[25, 10, 47, 45], kind="seam", rows=[[17, 21], [30, 33]],
                 minimum=20, floor=130, max_shift=10)
        art[30:33, 25:47] -= 13
        self.assertTrue(self.fact(art, **v)[1])
        art[30:33, 27:45, 2] += 22
        self.assertFalse(self.fact(art, **v)[1])

    def test_chin_material_is_continuous_in_every_channel(self):
        pic = np.full((72, 92, 3), 231, np.uint8)
        test = dict(kind="material", points=[[30, 23], [30, 52]], floor=175, max_span=14)
        self.assertTrue(self.fact(pic, **test)[1])
        pic[52, 30, 2] = 201
        self.assertFalse(self.fact(pic, **test)[1])

    def test_edges_and_empty_masks(self):
        self.assertTrue(mask(self.s, "linework", 75).any())
        self.assertEqual(overlap(self.s < 1, self.s < 1), 0)
        self.assertFalse(self.fact(self.s, box=[0, 0, 10, 10])[1])
        with self.assertRaises(ValueError):
            self.fact(self.s, box=[-1, 1, 15, 45])

    def test_ranking_includes_a_poor_overall_match(self):
        rows = [dict(frame=n, overlap=.9 if n < 8 else .15, peak=100-n)
                for n in range(9)]
        self.assertEqual([r["frame"] for r in nominations(rows)], [0, 5, 8])


def pilot_fixture():
    # The excerpt's saved clock makes these tests independent of the private WebM.
    plan = Plan.__new__(Plan)
    plan.data = read(DEFAULT)
    plan.shots = read(ROOT / plan.data["ledger"])["shots"]
    plan.score = read(DEFAULT.parent / plan.data["story"])
    plan.shot_slots = [s["slots"][0] for s in plan.score["sections"]] + [plan.data["frames"]]
    ex = plan.data["pilot"]
    plan.pilot = Unit("pilot", *ex["slots"], *ex["exposures"], (8, 9),
                      "excerpt", "excerpt", ROOT / ex["program"], ROOT / ex["checks"], (), "Cats")
    doc = (DEFAULT.parent / "clock.hpp").read_text().split("anchors={", 1)[1].split("};", 1)[0]
    anchors = [plan.pilot.start + int(s) for s in re.findall(r"\d+", doc)]
    plan.anchors = list(range(plan.pilot.first)) + anchors
    return plan


class ContractTests(unittest.TestCase):
    def setUp(self):
        self.plan = pilot_fixture()
        self.u = self.plan.pilot
        self.spec = read(self.u.checks)

    def check(self):
        validate_score(self.plan, self.plan.score)
        validate_spec(self.spec, self.plan, self.u)

    def test_reference_coverage(self):
        self.check()
        self.assertEqual(self.plan.drawing(self.u.start + 128), 2161)
        self.assertEqual(len(self.plan.score["sections"]), 31)
        self.assertEqual(len(self.plan.data["units"]), 10)

    def test_missing_first_pose_and_duplicated_neighbour(self):
        self.spec["cases"][0]["neighbours"][0] = 3
        with self.assertRaisesRegex(ValueError, "movement"):
            self.check()

    def test_unobserved_other_cat(self):
        self.spec["tracks"] = [r for r in self.spec["tracks"] if r["id"] != "arching-right"]
        with self.assertRaisesRegex(ValueError, "subject"):
            self.check()

    def test_bad_story_order_and_observation(self):
        self.plan.score["pilot"][1]["slots"][0] += 1
        with self.assertRaisesRegex(ValueError, "mistimed"):
            self.check()
        self.plan.score["pilot"][1]["slots"][0] -= 1
        row = self.plan.score["pilot"][1]
        row["reading"] = row["seen"]
        with self.assertRaisesRegex(ValueError, "Separate"):
            self.check()

    def test_measuring_a_smile_during_a_jump_cannot_pass(self):
        target = next(x for x in self.spec["checks"] if x["name"] == "Grin centre")
        target["frames"] = [348]
        with self.assertRaisesRegex(ValueError, "taunt"):
            verify_links(self.plan, self.u, self.spec)

    def test_recurrence_cannot_be_skipped(self):
        with self.assertRaisesRegex(ValueError, "Unreviewed"):
            list(expand_checks(self.spec, []))
        rows = [{"case": r["case"], "frames": [128, 128]} for r in self.spec["repeat"]]
        with self.assertRaisesRegex(ValueError, "Insufficient"):
            list(expand_checks(self.spec, rows))

    def test_missing_exposure(self):
        item = self.spec["tracks"][0]
        spec = {"tracks": [item]}
        rows = [{"frame": v-self.u.start, "drawing": i, "missing": False}
                for i, v in enumerate(self.plan.anchors) if self.u.start <= v < self.u.start+63]
        data = {item["id"]: dict(anchors=rows, slots=63, inspect=[0])}
        check_coverage(data, spec, self.plan, self.u)
        rows.pop(0)
        with self.assertRaisesRegex(ValueError, "Omitted"):
            check_coverage(data, spec, self.plan, self.u)

    def test_placeholders(self):
        self.assertFalse(observation("Still pending a visual check"))
        self.assertTrue(observation("The paw hides the far eye."))

    def test_unambiguous_inputs(self):
        with self.assertRaises(ValueError):
            strict_dict([("entry", 1), ("entry", 2)])
        with self.assertRaises(ValueError):
            outside(ROOT / "bad.mp4")
        with self.assertRaises(ValueError):
            within(ROOT, "../private.mov")


class AssemblyTests(unittest.TestCase):
    def test_unordered_inputs_and_holes(self):
        a = Piece(0, 19, Path("a"))
        b = Piece(19, 37, Path("b"))
        self.assertEqual(ordered([b, a], 0, 37), [a, b])
        for q in (Piece(18, 37, b.path), Piece(20, 37, b.path),
                  Piece(19, 36, b.path), Piece(19, 37, a.path)):
            with self.subTest(q=q), self.assertRaises(ValueError):
                ordered([a, q], 0, 37)

    def test_media_exclusion(self):
        with TemporaryDirectory() as d:
            with media_slot(d), self.assertRaisesRegex(RuntimeError, "waiting_resource"):
                with media_slot(d):
                    self.fail("Two jobs acquired the same workspace")
            with media_slot(d):
                pass

    def test_agreement_at_a_join(self):
        with TemporaryDirectory() as d:
            parent = Path(d).resolve()
            plan = SimpleNamespace(units={}, data={"frames": 10}, handoffs={5: {}})
            for i, name in enumerate(("u01", "u02")):
                plan.units[name] = SimpleNamespace(name=name, start=5*i, end=5*i+5)
                (parent / name).mkdir()
                for filename in ("proof.json", "editor.json"):
                    (parent / name / filename).write_text("{}")
            with patch("assembly.verify") as verify:
                pair = [(parent / name / "picture.mp4", {"5": {"order": "ABCD"}})
                        for name in plan.units]
                verify.side_effect = pair
                self.assertEqual(len(reviewed_parts(plan, parent)[0]), 2)
                changed = copy.deepcopy(pair)
                changed[1][1]["5"]["order"] = "DCBA"
                verify.side_effect = changed
                with self.assertRaisesRegex(ValueError, "Continuity"):
                    reviewed_parts(plan, parent)


if __name__ == "__main__":
    unittest.main()
