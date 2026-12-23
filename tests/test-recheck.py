"""Synthetic controls for the read-only second pass over a projected window."""
from types import SimpleNamespace
from pathlib import Path
from unittest import TestCase, main
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from recheck import detached, np, outcome, replay, rim


def clock(start, anchors, cuts=()):
    return SimpleNamespace(anchors=anchors, drawing=lambda t: sum(slot <= t for slot in anchors) - 1,
                           shot_slots=[start, *cuts], boundary=lambda i: "cut" if i else "opening")


class PrintTests(TestCase):
    def setUp(self):
        self.screen = np.zeros((96, 128), "u1")
        self.screen[0:34, 42:77] = 227
        self.gap = self.screen.copy()
        self.gap[:6, :] = 0

    def test_edge_is_screen_space_on_all_four_sides(self):
        for n, side in enumerate(("top", "left", "bottom", "right")):
            near, moved = (rim(np.rot90(tile, n)) for tile in (self.screen, self.gap))
            events = list(detached(near, moved, near))
            self.assertEqual([(edge, offset) for edge, _, offset in events], [(side, 6)])
            self.assertFalse(list(detached(moved, moved, moved)))
            self.assertFalse(list(detached(near, near, near)))

    def test_single_slot_lost_feature_and_held_return(self):
        # Protect the exposed tip even on a pose registered only as a repeat.
        rule = dict(name="tip", kind="visibility", frames=[0], box=[42, 0, 43, 1],
                    levels=[140, 140], material="light", area=[1, 1])
        spec = dict(checks=[rule], repeat=[dict(case="reach", min_matches=2, apply=["tip"])])
        proof = dict(recurrences=[dict(case="reach", frames=[1, 2])],
                     measurements=[{}, {}, {}])
        unit = SimpleNamespace(start=900, length=3, review=lambda: spec)
        plan = clock(900, [900, 902])
        calls = []

        def source(slot):
            calls.append(slot)
            return self.screen

        frames = [self.screen, self.gap, self.screen]
        count, issues, marks = replay(plan, unit, proof, source, frames.__getitem__)
        self.assertEqual(calls, [900, 901, 902])
        self.assertEqual(count, 3)
        self.assertEqual([x[0] for x in issues["tip"]], [901])
        self.assertEqual(marks["top"][0][0], 901)
        frames[1] = self.screen
        self.assertEqual(replay(plan, unit, proof, source, frames.__getitem__), (3, {}, {}))
        proof["measurements"].pop()
        with self.assertRaisesRegex(ValueError, "Incomplete replay"):
            replay(plan, unit, proof, source, frames.__getitem__)

    def test_a_new_drawing_is_never_tagged_as_an_in_between(self):
        plan = clock(86, [86, 87, 88])
        unit = SimpleNamespace(start=86, length=3, review=lambda: dict(checks=[]))
        proof = dict(recurrences=[], measurements=[])
        pieces = [self.screen, self.gap, self.screen]
        self.assertEqual(replay(plan, unit, proof, None, pieces.__getitem__), (0, {}, {}))
        cut = clock(86, [86, 88], [88])
        self.assertEqual(replay(cut, unit, proof, None, pieces.__getitem__), (0, {}, {}))

    def test_nomination_prevents_a_clean_report(self):
        self.assertEqual(outcome({}, {}), 0)
        self.assertEqual(outcome({}, {"top": [(901, 52, 6)]}), 3)
        self.assertEqual(outcome({"tip": [(901, {})]}, {"top": [(901, 52, 6)]}), 1)

    def test_preserve_reference_stack_and_the_original_threshold(self):
        rule = dict(name="edge", kind="visibility", frames=[0], box=[0, 0, 1, 1],
                    levels=[140, 139], material="light", area=[1, 1], reference_frames=[0, 1, 2])
        unit = SimpleNamespace(start=212, length=3, review=lambda: dict(checks=[rule]))
        plan = clock(212, [212])
        proof = dict(recurrences=[], measurements=[{}])
        dim = np.full_like(self.screen, 139)
        sources = [self.screen, np.full_like(dim, 211), np.full_like(dim, 155)]
        _, issues, _ = replay(plan, unit, proof, lambda n: sources[n-212], lambda i: dim)
        self.assertEqual(issues["edge"], [(212, dict(source_pixels=1, print_pixels=0))])


if __name__ == "__main__":
    main()
