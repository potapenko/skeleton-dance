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
sys.path.insert(0, str(ROOT / "tests"))
sys.path.insert(0, str(ROOT / "engine"))
from assembly import Piece, ordered, reviewed_parts, transitions, select_range, reusable, remember, SAMPLE
from editorial import validate_spec, expand_checks, observation
from media import media_slot
from measure import np, measure, mask, overlap
from screening import local_error, nominations, check_coverage
from story import control_frames, validate_score, verify_links
from units import DEFAULT, Plan, Unit, read, strict_dict, within, outside, write
from history import check_rules, compare, note, next_round, latest, findings, check_findings
from windows import select_windows, outline, neighbours
from media import sha


class DetailTests(unittest.TestCase):
    def test_axis_brow_and_seed(self):
        y,x=np.indices((48,48))
        lid=lambda k:np.where(y>=17+k*(x-24),0,210).astype(np.uint8)
        eye=np.where((x-24)**2/25+(y-24)**2/121<1,0,210).astype(np.uint8)
        a=dict(kind="axis",box=[0,0,48,48],seed=[24,24],material="dark",levels=[90,90],
               max_distance=1,max_angle=4,max_radius=1)
        self.assertTrue(measure(eye,eye,a)[1])
        self.assertFalse(measure(eye,eye.T,a)[1])
        self.assertFalse(measure(eye,eye,dict(a,seed=[4,5]))[1])
        brow=dict(a,kind="brow",max_edge=1)
        self.assertTrue(measure(lid(.3),lid(.3),brow)[1])
        self.assertFalse(measure(lid(.3),lid(-.3),brow)[1])

    def test_extra_or_missing_feather(self):
        smooth=np.full((50,60),200,np.uint8)
        smooth[:,16:42]=0
        spiky=smooth.copy()
        spiky[8:12,12:16]=0
        rule=dict(kind="relief",box=[0,0,60,50],count=0,material="dark",side="left",
                  levels=[90,90],step=1.5,spacing=5,radius=2,miss=0,extra=0,max_distance=5)
        self.assertTrue(measure(smooth,smooth,rule)[1])
        self.assertFalse(measure(smooth,spiky,rule)[1])
        self.assertFalse(measure(spiky,smooth,dict(rule,count=1))[1])
        self.assertTrue(measure(spiky,spiky,dict(rule,count=1))[1])
        self.assertFalse(measure(spiky,np.roll(spiky,8,axis=0),dict(rule,count=1))[1])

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


def window_fixture():
    # Synthetic only between the pinned shot starts. The integration run
    # uses the actual file. Offline tests do not ship the private clock.
    plan=pilot_fixture()
    book=read(ROOT/plan.data["ledger"])
    indices=[s["frame"] for s in book["shots"]]+[plan.data["drawings"]]
    anchors=[]
    for i,(a,b) in enumerate(zip(indices,indices[1:])):
        start,end=plan.shot_slots[i:i+2]
        anchors.extend(start+round((end-start)*j/(b-a)) for j in range(b-a))
    owl=(DEFAULT.parent/"units/owl/clock.hpp").read_text().split("starts={",1)[1].split("};",1)[0]
    anchors[449:642]=[1124+int(s) for s in re.findall(r"\d+",owl)]
    # A nominal rate can move an internal handoff by a frame. Pin the
    # exposed window boundaries to the source, including the first step.
    for index,frame in ((865,2165),(1850,4630),(2758,6902),(3975,9947),
                        (4594,11496),(5134,12848),(5622,14069),(6925,17330)):
        anchors[index]=frame
    anchors[2110:2303]=plan.anchors[2110:2303]
    with patch("units.anchors",return_value=anchors):
        return select_windows(Plan())


class ListeningCopyTests(unittest.TestCase):
    def setUp(self):
        import runpy
        directory=ROOT if (ROOT/"sync-print.py").exists() else DEFAULT.parent/"standalone"
        self.sync=runpy.run_path(str(directory/"sync-print.py"))

    def test_absolute_audio_clock_includes_the_last_partial_interval(self):
        span=self.sync["sample_range"]
        self.assertEqual(span(0,19861),(0,15888648))
        self.assertEqual(span(5280,5761),(4224000,4608800))
        self.assertEqual(span(19860,19861),(15888000,15888648))
        for start,stop in ((-1,1),(0,0),(9,8),(0,19862),(1.5,4),(False,2)):
            with self.assertRaises(ValueError):
                span(start,stop)

    def test_sound_is_bound_to_the_requested_picture_and_source(self):
        with TemporaryDirectory() as tmp:
            folder=Path(tmp)
            movie=folder/"picture.mp4"
            movie.write_bytes(b"test fixture")
            write(folder/"render.json",dict(assignment=dict(slots=[5280,5761]),
                                           candidate=sha(movie),rehearsal=False))
            self.assertEqual(self.sync["bounds"](movie),[5280,5761])
            movie.write_bytes(b"different print")
            with self.assertRaises(ValueError):
                self.sync["bounds"](movie)
            screen=folder/"review.mp4"
            screen.write_bytes(b"silent screening")
            write(folder/"screen.json",dict(movie=sha(screen),slots=[6902,9947]))
            self.assertEqual(self.sync["bounds"](screen),[6902,9947])
            write(folder/"joins.json",dict(movie=sha(screen),slots=[0,19861]))
            with self.assertRaises(ValueError):
                self.sync["bounds"](screen)
            config=folder/"sound.json"
            write(config,dict(wave="track.wav",sha256="0"*64,title="Test"))
            (folder/"track.wav").write_bytes(b"other take")
            with self.assertRaisesRegex(ValueError,"handoff has changed"):
                self.sync["handoff"](config)

    def test_stereo_alignment_after_a_nonzero_start(self):
        import wave
        with TemporaryDirectory() as tmp:
            wav=Path(tmp)/"test.wav"
            raw=Path(tmp)/"decoded.f32"
            stereo=np.random.default_rng(9).integers(-8388608,8388608,
                                                      size=(25800,2),dtype=np.int32)
            with wave.open(str(wav),"wb") as audio:
                audio.setparams((2,3,48000,0,"NONE",""))
                audio.writeframes(stereo.astype("<i4").view(np.uint8).reshape(-1,4)[:,:3].tobytes())
            expected=(stereo[800:]/8388608.).astype("<f4")
            expected.tofile(raw)
            check=self.sync["agreement"]
            np.testing.assert_allclose(check(wav,raw,800,25800),[1.,1.])
            for bad in (expected[:,::-1],np.roll(expected,1,axis=0),expected*.5,expected[:-1]):
                bad.tofile(raw)
                with self.assertRaises(ValueError):
                    check(wav,raw,800,25800)


class SelectedTakeTests(unittest.TestCase):
    def setUp(self):
        import runpy
        directory=ROOT if (ROOT/"select-takes.py").exists() else DEFAULT.parent/"standalone"
        self.pick=runpy.run_path(str(directory/"select-takes.py"))

    def test_recalibration_keeps_limits_notes_and_exposures(self):
        rule=dict(name="toe",box=[10,3,80,16],levels=[151,152],kind="shape",max_edge=2.8)
        old=dict(assignment={"id":"w16"},edition="film",baseline="earlier",
                 rules={"tracks":[],"cases":[],"checks":[rule]},
                 measurements=[{"check":"toe @ 518"},{"check":"toe @ 558"}])
        active=copy.deepcopy(old)
        active["rules"]["checks"][0]["largest"]=True
        self.pick["registration"](old,active)
        self.assertNotIn("largest",old["rules"]["checks"][0])
        for field in ("assignment","edition","baseline"):
            with self.assertRaises(ValueError):
                self.pick["registration"](old,dict(active,**{field:None}))
        with self.assertRaisesRegex(ValueError,"measured frames"):
            self.pick["registration"](old,dict(active,measurements=active["measurements"][:1]))
        active["rules"]["checks"][0]["max_edge"]=3.
        with self.assertRaisesRegex(ValueError,"Changed or removed"):
            self.pick["registration"](old,active)
        note={"edge":{"frame":9660,"candidate":"old"}}
        self.pick["retain_notes"](note,dict(note,recheck={"frame":9700}))
        for changes in ({},{"edge":{"frame":9661,"candidate":"new"}}):
            with self.assertRaisesRegex(ValueError,"lost finding"):
                self.pick["retain_notes"](note,changes)

    def test_selection_is_explicit_and_remains_current(self):
        with TemporaryDirectory() as tmp:
            root=Path(tmp).resolve()
            takes=root/"takes"
            ordinary=takes/"w11"
            ordinary.mkdir(parents=True)
            (takes/"w12").mkdir()
            other=root/"registered"/"w12"
            other.mkdir(parents=True)
            units=[SimpleNamespace(name=k) for k in ("w11","w12")]
            choice=("w12",str(other))
            plan=self.pick["choose"](units,takes,[choice])
            self.assertEqual(plan,{"w11":ordinary,"w12":other})
            for bad in ([choice,choice],[("w11",str(other))],[("w13",str(other))]):
                with self.assertRaises(ValueError):
                    self.pick["choose"](units,takes,bad)
            link=root/"w12"
            link.symlink_to(other,target_is_directory=True)
            with self.assertRaises(ValueError):
                self.pick["choose"](units,takes,[("w12",link)])
            selected=other/"pass-0002"
            proof=selected/"review"
            picture=selected/"print"
            proof.mkdir(parents=True)
            picture.mkdir()
            write(proof/"proof.json",{"images":{"edges.png":"linked"}})
            write(proof/"editor.json",{"reviewer":"unit test"})
            write(picture/"render.json",{})
            (picture/"picture.mp4").write_bytes(b"test")
            (proof/"edges.png").write_bytes(b"evidence")
            facts={"w12":{"series":str(other),"pass":"pass-0002",
                         "proof":sha(proof/"proof.json"),"review":sha(proof/"editor.json")}}
            path=root/"selection"
            self.pick["bind"](path,facts)
            self.pick["match"](path,facts)
            with self.assertRaises(ValueError):
                self.pick["bind"](path,facts)
            (other/"notes").mkdir()
            write(other/"notes/eye.json",{"id":"eye"})
            with self.assertRaisesRegex(ValueError,"Different evidence"):
                self.pick["match"](path,facts)
            (other/"pass-0003").mkdir()
            with self.assertRaisesRegex(ValueError,"latest pass"):
                self.pick["match"](path,facts)


class ProjectorQueueTests(unittest.TestCase):
    def test_waiting_note_cannot_follow_a_new_pass(self):
        import runpy
        import workflow
        from contextlib import contextmanager
        scripts=ROOT if (ROOT/"take.py").exists() else DEFAULT.parent/"standalone"
        with TemporaryDirectory() as tmp:
            series=Path(tmp).resolve()
            (series/"pass-0001").mkdir()

            @contextmanager
            def changing_print(wait):
                self.assertEqual(wait,12)
                (series/"pass-0002").mkdir()
                yield

            with patch.dict(sys.modules,{"serial":SimpleNamespace(reserve=changing_print,wait_seconds=int)}), \
                 patch.object(sys,"path",sys.path.copy()):
                front=runpy.run_path(str(scripts/"take.py"))
            args=front["parse"](["--wait","12","--source","unneeded.webm","note","w08",
                 "--series",str(series),"--id","hand","--frame","5264","--text","Check the fingers."])
            with patch.object(workflow,"Plan",return_value=window_fixture()),patch.object(workflow,"note") as add:
                with self.assertRaisesRegex(ValueError,"latest pass changed"):
                    front["run"](args)
                add.assert_not_called()
            self.assertFalse((series/"notes").exists())

    def test_window_wait_does_not_open_a_pass(self):
        import fcntl
        import os
        import shutil
        import subprocess
        from inspect import getfile, unwrap
        # The exported kit puts the waiting front end at its root.
        scripts=ROOT if (ROOT/"take.py").exists() else DEFAULT.parent/"standalone"
        with TemporaryDirectory() as name:
            folder=Path(name)
            film=folder/"project"
            (film/"engine").mkdir(parents=True)
            for script in ("take.py","serial.py"):
                shutil.copyfile(scripts/script,film/script)
            media=Path(getfile(unwrap(media_slot)))
            shutil.copyfile(media,film/"engine"/media.name)
            def attempt(wait):
                command=[sys.executable,"-B",film/"take.py","--wait",str(wait),
                         "--source",folder/"input.webm","cycle","w08","--packet",folder/"packet",
                         "--series",folder/"history","--baseline",folder/"earlier.mp4",
                         "--scratch",folder/"scratch"]
                env={k:v for k,v in os.environ.items() if k!='PYTHONPATH'}
                return subprocess.run(command,cwd=film,env=env,text=True,capture_output=True,timeout=8)
            fd=os.open(film,os.O_RDONLY)
            try:
                fcntl.flock(fd,fcntl.LOCK_EX)
                for wait in (-1,901):
                    bad=attempt(wait)
                    self.assertEqual(bad.returncode,2,bad.stderr)
                for wait in (0,1):
                    result=attempt(wait)
                    self.assertEqual(result.returncode,1,result.stderr)
                    self.assertIn("waiting_resource",result.stderr)
                    self.assertFalse((folder/"history").exists())
                    self.assertFalse((folder/"scratch").exists())
            finally:
                os.close(fd)
            # A long queue allowance does not extend the child runtime
            # or create another worker. The short checks above retain
            # their immediate and one-second failure behaviours.
            probe=[sys.executable,"-B",film/"serial.py","--wait","900","6",
                   sys.executable,"-B","-c","print('one projection')"]
            proof=subprocess.run(probe,cwd=film,capture_output=True,text=True,timeout=10)
            self.assertEqual(proof.returncode,0,proof.stderr)
            self.assertEqual(proof.stdout.strip(),"one projection")


class EncodedJoinTests(unittest.TestCase):
    @patch("builtins.print")
    def test_stable_stones_do_not_clear_the_gold_on_the_right_cat(self,_):
        from joins import check_pale_coat
        views=np.full((8,360,488,3),(117,196,237),np.uint8)
        views[:4,99:109,382:394]=(210,242,252)
        self.assertEqual(check_pale_coat(views),[])
        for n in range(4):
            wrong=views.copy()
            wrong[n,99:109,382:394]=(117,196,237)
            self.assertEqual(check_pale_coat(wrong),
                             [f"{5759+n} check the pale cat against the moon"])
        with self.assertRaises(ValueError):
            check_pale_coat(views[:3])

    @patch("builtins.print")
    def test_rail_does_not_drag_the_rider_across_the_clearing(self,_):
        from joins import TRAVEL,check_set,lead,delta
        from measure import cv
        frame=12848
        shifts,_=TRAVEL[frame]
        y,x=np.indices((360,488))
        bare=np.repeat((((y//7+x//9)%2)*90+30).astype(np.uint8)[:,:,None],3,axis=2)
        batch=np.repeat(bare[None],8,axis=0)
        # A bent rider was in front of the distant set. Only the set
        # follows the camera at the next two anchors.
        batch[0,98:150,146:170]=240
        for dt,dx,dy in shifts:
            slot=lead(frame)+dt
            motion=np.float32([[1,0,dx],[0,1,dy]])
            batch[slot]=cv.warpAffine(bare,motion,(488,360))
        ghost=cv.warpAffine(batch[0],motion,(488,360))
        self.assertGreater(delta(ghost,batch[slot],(8,94,130,151)),4.)
        self.assertEqual(check_set(batch,frame),[])
        for dt,_,_ in shifts:
            damaged=batch.copy()
            panel=damaged[lead(frame)+dt,94:151,8:94]
            panel[:]=np.roll(panel,5,axis=0)
            self.assertIn(f"{frame+dt} lost the travelling rail",check_set(damaged,frame))

    @patch("builtins.print")
    def test_first_strike_keeps_each_lit_surface(self,_):
        from joins import STRIKE_FIELDS,check_rib_light
        batch=np.zeros((8,360,488,3),np.uint8)
        for l,t,r,b in STRIKE_FIELDS.values():
            batch[:,t:b,l:r]=(164,200,235)
        self.assertEqual(check_rib_light(batch,14069),[])
        for part,(l,t,r,b) in STRIKE_FIELDS.items():
            bad=batch.copy()
            bad[3,t:b,l:r,0]-=15
            self.assertEqual(check_rib_light(bad,14069),[f"14069 changed light on {part}"])
            bad[3,t:b,l:r]=0
            self.assertEqual(check_rib_light(bad,14069),[f"14069 missing lit {part}"])

    @patch("builtins.print")
    def test_low_row_checks_each_figure_and_the_first_lift(self,_):
        from joins import check_row_ink
        # Darker at the right of the negative. The actual rise uncovers
        # more of the hands on dancer 3, starting in the in-between.
        original=np.full((4,360,488),110,np.uint8)
        print_frames=np.full((8,360,488,3),124,np.uint8)
        for j,x in enumerate((52,172,297,417)):
            original[:,240:260,x:x+18]=180
            print_frames[:,240:260,x:x+18]=212
            original[:,270:310,x:x+14+j*3]=47
            print_frames[:,270:310,x:x+20]=24
        original[2:,270:310,317:337]=47
        print_frames[3,270:310,317:327]=24
        print_frames[4:,270:310,317:337]=24
        self.assertEqual(check_row_ink(print_frames,original),[])
        # Identical total ink, but opposite errors in two separate figures.
        swapped=print_frames.copy()
        swapped[2,270:310,72:82]=24
        swapped[2,270:310,172:182]=124
        self.assertEqual(swapped[2].sum(),print_frames[2].sum())
        self.assertEqual(check_row_ink(swapped,original),
                         [f"10846 changed ink on dancer {i} from the left" for i in (1,2)])
        # A good anchor cannot hide an error one frame later.
        delayed=print_frames.copy()
        delayed[3,270:310,317:327]=124
        self.assertEqual(check_row_ink(delayed,original),
                         ["10847 changed ink on dancer 3 from the left"])
        missed=print_frames.copy()
        missed[1,270:310,417:437]=124
        self.assertEqual(check_row_ink(missed,original),
                         ["10845 missing light or ink on dancer 4 from the left"])
        missed=print_frames.copy()
        missed[2,:,364:]=0
        self.assertEqual(check_row_ink(missed,original),
                         ["10846 missing light or ink on dancer 4 from the left"])
        with self.assertRaises(ValueError):
            check_row_ink(print_frames[:3],original)
        with self.assertRaises(ValueError):
            check_row_ink(print_frames,np.full_like(original,110))

    @patch("builtins.print")
    def test_static_graves_do_not_clear_a_bone_colour_jump(self,_):
        from joins import BONE_FIELDS,check_rib_light
        hold=np.zeros((8,360,488,3),np.uint8)
        for index,box in enumerate(BONE_FIELDS.values()):
            l,t,r,b=box
            hold[:,t:b,l:r]=(169+index,200+index,228+index)
        hold[2,270:272,432:438]=0
        self.assertEqual(check_rib_light(hold),[])
        for part,(l,t,r,b) in BONE_FIELDS.items():
            altered=hold.copy()
            altered[2:,t:b,l:r,0]+=20
            self.assertEqual(check_rib_light(altered),[f"17330 changed light on {part}"])
            altered[3,t:b,l:r]=0
            self.assertEqual(check_rib_light(altered),[f"17330 missing lit {part}"])
        with self.assertRaises(ValueError):
            check_rib_light(hold[:4])

    def test_shoulder_tilt_does_not_hide_an_eye(self):
        from joins import check_quartet,bridge_slots
        poses=bridge_slots()
        images=np.full((8,180,488),205,np.uint8)
        for frame,centres in enumerate(poses):
            for x,y in centres:
                images[frame,y-4:y+4,x-13:x-2]=14
                images[frame,y-4:y+4,x+2:x+13]=14
        anchors=images[[0,2,5,7]]
        self.assertEqual(check_quartet(images,anchors),[])
        for i,centres in enumerate(poses):
            for actor,(x,y) in enumerate(centres,1):
                for a,b,value in ((-13,-2,205),(2,13,205),(-4,4,14)):
                    spoiled=images.copy()
                    spoiled[i,y-5:y+5,x+a:x+b]=value
                    self.assertEqual(check_quartet(spoiled,anchors),
                                     [f"{9945+i} inspect both sockets on dancer {actor} from the left"])

    def test_whole_picture_and_partial_ranges_do_not_share_a_receipt(self):
        from joins import screening
        with TemporaryDirectory() as tmp:
            root=Path(tmp)
            whole=root/"joins.json"
            part=root/"screen.json"
            write(whole,dict(bounds=None))
            self.assertIsNone(screening(root)["bounds"])
            whole.rename(part)
            with self.assertRaises(ValueError):screening(root)
            part.unlink()
            write(part,dict(bounds=["w16","w21"]))
            self.assertEqual(screening(root)["bounds"],["w16","w21"])
            write(whole,dict(bounds=None))
            with self.assertRaises(ValueError):screening(root)

    @patch("builtins.print")
    def test_returning_sets_and_both_directions(self,_):
        from joins import FIXED,TRAVEL,lead,check_set
        from measure import cv
        plan=window_fixture()
        opening={1604,2165,4630,5280,5761,6902}
        self.assertEqual(set(FIXED)|set(TRAVEL)|opening,set(plan.handoffs))
        y,x=np.indices((360,488))
        tex=np.stack([((x//5+2*y//11)%3)*72]*3,axis=2).astype(np.uint8)
        for frame,patches in FIXED.items():
            batch=np.repeat(tex[None],8,axis=0)
            self.assertEqual(check_set(batch,frame),[])
            name,(x0,y0,x1,y1)=patches[-1]
            batch[lead(frame)+1,y0:y1,x0:x1]=0
            self.assertIn(f"{frame+1} moved the held {name}",check_set(batch,frame))
        for frame,(movement,patches) in TRAVEL.items():
            batch=np.repeat(tex[None],8,axis=0)
            self.assertTrue(check_set(batch,frame))
            for dt,dx,dy in movement:
                batch[lead(frame)+dt]=cv.warpAffine(tex,np.float32([[1,0,dx],[0,1,dy]]),(488,360))
            self.assertEqual(check_set(batch,frame),[])
            batch[lead(frame)]=batch[0]
            self.assertIn(f"{frame} lost the travelling {patches[0][0]}",check_set(batch,frame))

    @patch("builtins.print")
    def test_hold_checks_each_stone(self,_):
        from joins import check_stones
        frame=np.zeros((360,488,3),np.uint8)
        frame[210:285:2]=49
        batch=np.repeat(frame[None],8,axis=0)
        self.assertEqual(check_stones(batch,5280),[])
        for name,x in (("left",125),("middle",228),("right",342)):
            changed=batch.copy()
            changed[2:,245:276,x-5:x+13]+=24
            self.assertEqual(check_stones(changed,5280),[f"5280 {name} stone changed"])
        self.assertEqual(len(check_stones(np.zeros_like(batch),5280)),3)

    @patch("builtins.print")
    def test_pan_preserves_toe_and_world(self,_):
        from joins import check_pan
        from measure import cv
        still=np.zeros((360,488,3),np.uint8)
        still[:200,::8]=180
        samples=[]
        for k,(dx,dy) in enumerate(((0,0),(6.08,.263),(12.16,.527),(18.24,.79),(18.453,.706))):
            frame=cv.warpAffine(still,np.float32([[1,0,dx],[0,1,dy]]),(488,360))
            frame[308:315,183+k*3:244+k*3]=210
            samples.append(frame)
        anchors=samples[0],samples[3]
        self.assertEqual(check_pan(samples,*anchors),[])
        for i in range(4):
            missing=np.stack(samples)
            missing[i,304:325]=0
            self.assertEqual(check_pan(missing,*anchors),[f"{6899+i} lost the planted toe"])
        stalled=np.stack(samples)
        stalled[3,:200]=stalled[2,:200]
        self.assertIn("6902 tree left the common pan",check_pan(stalled,*anchors))
        blank=np.stack(samples)
        blank[:,:200]=0
        self.assertIn("6902 no detail on rail",check_pan(blank,*anchors))


class WindowTests(unittest.TestCase):
    def test_all_ranges_and_continuing_actions(self):
        plan=window_fixture()
        self.assertEqual(len(plan.units),30)
        self.assertEqual(sum(u.length for u in plan.units.values()),19861)
        self.assertEqual(sum(u.stop-u.first for u in plan.units.values()),7936)
        self.assertEqual(len(plan.handoffs),14)
        self.assertEqual(transitions(plan,["w02","w03"]),[(1604,"join")])
        self.assertEqual(transitions(plan,["w04","w05"]),[(2898,"cut")])
        for k in ("w08","w09","w12","w17","w23","w28"):
            self.assertEqual(dict(transitions(plan))[plan.units[k].start],"join")
        for ids in (["w03","w02"],["w01","w30"],["w03","w03"],["w02","missing"]):
            with self.assertRaises(ValueError):select_range(plan,ids)
        self.assertEqual(neighbours(plan,plan.get("w01"))[0],0)
        self.assertEqual(neighbours(plan,plan.get("w30"))[1],7936)

    def test_handoff_instructions_and_clocks(self):
        plan=window_fixture()
        for u in plan.units.values():
            body=outline(plan,u)
            cycle=next(line for line in body.splitlines() if " cycle " in line)
            self.assertIn('--packet "$PACKET"',cycle)
            self.assertIn('--series "$SERIES"',cycle)
        for k in ("w02","w09"):
            u=plan.get(k)
            validate_spec(u.review(),plan,u)
        self.assertIn("[1404, 1604)",outline(plan,plan.get("w02")))
        self.assertIn("[1604, 2165)",outline(plan,plan.get("w03")))
        cat=plan.get("w09")
        self.assertEqual((cat.length,cat.comparison_frames),(481,480))
        self.assertEqual([plan.drawing(i) for i in range(5759,5763)],[2301,2301,2302,2302])
        self.assertEqual(sum(480 in control_frames(r) for r in cat.review()["checks"]),7)
        self.assertEqual(max(c["frame"] for c in plan.pilot.review()["cases"]),479)

    def test_range_requires_both_owners_only_for_internal_joins(self):
        p=window_fixture()
        with TemporaryDirectory() as d:
            parent=Path(d).resolve()
            for k in ("w02","w03"):
                folder=parent/k/"pass-0001/review"
                folder.mkdir(parents=True)
                for file in ("proof.json","editor.json"):write(folder/file,{})
            def fake(plan,u,folder):
                return folder/"take.mp4",{"1604":{"pose":"same"},"2165":{"pose":"outgoing"}}
            with patch("assembly.verify",side_effect=fake):
                parts,_=reviewed_parts(p,parent,["w02","w03"])
                self.assertEqual((parts[0].first,parts[1].end),(1124,2165))
                with self.assertRaises(ValueError):reviewed_parts(p,parent)
                with self.assertRaises(ValueError):reviewed_parts(p,parent,["w02","w04"])

    def test_changed_recovery_chunk_never_reused(self):
        with TemporaryDirectory() as d:
            root=Path(d).resolve()
            film=root/"movie"
            signal=root/"signal"
            film.write_bytes(b"checked")
            signal.write_bytes(bytes(2*SAMPLE))
            remember(root,5,7,"same",film,signal)
            old,_=reusable(root,5,7,"same")
            with self.assertRaises(ValueError):reusable(root,5,7,"changed")
            old.write_bytes(b"changed")
            with self.assertRaises(ValueError):reusable(root,5,7,"same")

    def test_history_cannot_lose_a_prior_control(self):
        spec=read(DEFAULT.parent/"units/owl/review.json")
        for key in ("checks","tracks","cases","regressions"):
            removed=copy.deepcopy(spec)
            removed[key].pop()
            with self.assertRaises(ValueError):check_rules(spec,removed)
        a={"measurements":[{"check":"wing @ 12","pass":True,"candidate":{"p95_edge_px":.6}}],
           "images":{"wing.png":"a"},"candidate":"first","edition":"negative","failures":[]}
        b=copy.deepcopy(a)
        b["candidate"]="second"
        b["measurements"][0]["candidate"]["p95_edge_px"]=2
        self.assertIn("wing",compare(a,b)["inspect_again"])
        b["measurements"][0]["pass"]=False
        b["failures"]=["wing @ 12"]
        self.assertEqual(compare(a,b)["regressions"],b["failures"])
        self.assertEqual(compare(b,a)["repaired"],b["failures"])
        with self.assertRaises(ValueError):compare(b,b)
        with self.assertRaises(ValueError):compare(a,dict(b,measurements=[]))

    def test_findings_survive_until_the_actual_revision_is_checked(self):
        u=window_fixture().get("w02")
        with TemporaryDirectory() as d:
            series=Path(d).resolve()
            old,_=next_round(series,None)
            review=old/"review"
            review.mkdir(parents=True)
            film=old/"take.mp4"
            film.write_bytes(b"earlier")
            data={"assignment":u.contract(),"candidate":sha(film),"inputs":{"candidate":str(film)}}
            write(review/"proof.json",data)
            note(series,u,"fork",1522,"The fork bends too early")
            with self.assertRaises(ValueError):note(series,u,"late",1604,"Wrong window")
            with self.assertRaises(FileExistsError):note(series,u,"fork",1522,"Second description")
            notes=findings(series,u)
            self.assertEqual(notes["fork"]["frame"],1522)
            good={"unresolved":[],"resolutions":{"fork":{"repair":"Delayed the far twig hinge",
                 "recheck":"Both sides now follow the photographed curve"}}}
            with self.assertRaises(ValueError):check_findings(notes,dict(data,notes=notes),good,observation)
            changed=dict(data,candidate="later",notes=notes)
            with self.assertRaises(ValueError):check_findings(notes,changed,dict(good,unresolved=["fork"]),observation)
            with self.assertRaises(ValueError):check_findings(notes,changed,dict(good,resolutions={}),observation)
            check_findings(notes,changed,good,observation)
            new,prior=next_round(series,None)
            self.assertEqual(prior,review)
            with self.assertRaises(ValueError):next_round(series,series/"earlier")
            new.mkdir()
            with self.assertRaises(ValueError):latest(series)
            film.write_bytes(b"swapped")
            with self.assertRaises(ValueError):findings(series,u)


if __name__ == "__main__":
    unittest.main()
