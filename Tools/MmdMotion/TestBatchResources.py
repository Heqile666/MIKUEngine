"""Small regression tests for batch output handling. No engine or GPU required."""
from contextlib import ExitStack, nullcontext, redirect_stderr
from io import StringIO
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import BatchResources as batch
import ExportDance


class BatchResourcesTests(unittest.TestCase):
    def setUp(self):
        stack = ExitStack()
        self.addCleanup(stack.close)
        stack.enter_context(patch.object(batch, "_job_slot", nullcontext))
        stack.enter_context(redirect_stderr(StringIO()))
        self.run_job = stack.enter_context(patch.object(batch, "_run"))
        self.folder = Path(stack.enter_context(TemporaryDirectory()))
        self.output = self.folder / "clip.mp4"

    def encode(self):
        return batch.encode_h264("ffmpeg", ["-i", "source.mp4", "-vf", "trim=start_frame=1"],
                                 self.output)

    def test_retry_only_hardware_failure(self):
        def encode(cmd, **kwargs):
            dst = Path(cmd[-1])
            self.assertFalse(dst.exists())
            if "h264_nvenc" in cmd:
                dst.write_bytes(b"partial")
                raise subprocess.CalledProcessError(1, cmd, stderr=b"No NVENC capable devices")
            self.assertIn("libx264", cmd)
            self.assertEqual(cmd[-3:-1], ["-threads", 2])
            dst.write_bytes(b"complete")

        self.run_job.side_effect = encode
        self.assertEqual(self.encode(), "libx264")
        self.assertEqual(self.run_job.call_count, 2)
        self.assertEqual(self.output.read_bytes(), b"complete")
        self.assertEqual(list(self.folder.iterdir()), [self.output])

    def test_broken_input_is_not_retried(self):
        self.run_job.side_effect = subprocess.CalledProcessError(1, "ffmpeg", stderr=b"Input error")
        with self.assertRaises(subprocess.CalledProcessError):
            self.encode()
        self.run_job.assert_called_once()
        self.assertEqual(list(self.folder.iterdir()), [])

    def test_existing_output_protects_log_too(self):
        self.output.write_bytes(b"previous")
        log = self.folder / "render.log"
        log.write_bytes(b"previous log")
        with self.assertRaises(FileExistsError):
            self.encode()
        with self.assertRaises(FileExistsError):
            batch.run_batch(["engine"], output=self.output, log=log)
        self.run_job.assert_not_called()
        self.assertEqual(log.read_bytes(), b"previous log")
        self.assertEqual(self.output.read_bytes(), b"previous")

    def test_capture_budget_is_shared_and_only_narrows_affinity(self):
        mask = 0b101010101010
        for load, count in [(12.,6),(55.,2),(62.,2),(63.,1),(90.,1),(37.,6)]:
            budget = batch._budget_mask(mask, load, 70)
            self.assertEqual(budget.bit_count(), count)
            self.assertEqual(budget & mask, budget)
        self.assertEqual(batch._budget_mask(8, 68., 70), 8)

    def test_pair_rejects_overlap_and_previous_outputs_before_launch(self):
        existing = self.folder/'b.mp4'
        existing.write_bytes(b'keep')
        first = (['engine'], self.folder/'a.log', self.output)
        with self.assertRaises(ValueError):
            batch.run_captures([first, first])
        with patch.object(batch, 'configure_batch', return_value=3):
            with self.assertRaises(FileExistsError):
                batch.run_captures([first, (['engine'], self.folder/'b.log', existing)])
        self.assertFalse(self.output.exists())
        self.assertFalse(first[1].exists())
        self.assertEqual(existing.read_bytes(), b'keep')

    def test_preroll_never_consumes_a_performance_frame(self):
        for count, cuts in ((1, []), (500, []), (500, [11,45,175,380,437,499])):
            actual = []
            for first, end in ExportDance.split(cuts, count, 120):
                self.assertIn(first,[0,*cuts])
                samples, keys, warm = ExportDance.part_indices(first,end,count)
                self.assertEqual(keys[1:-1],samples)
                self.assertEqual(samples[warm:],list(range(first,end)))
                self.assertTrue(all(0 <= k < count for k in keys))
                actual.extend(samples[warm:])
            self.assertEqual(actual,list(range(count)))

    def test_refill_short_take_before_long_take_finishes(self):
        # A long first shot spans the rest of the queue. Simulate the clock
        # so the test also exercises the stagger without sleeping.
        now = 0
        events = []
        running = []
        class Capture:
            def __init__(self, argv, **kwargs):
                self.args = argv
                self.end = now + int(argv[0])
                events.append(('start', argv[1]))
                running.append(self)
                if len(running) > 2:
                    raise AssertionError('Exceeded worker limit')

            def poll(self):
                if now >= self.end:
                    if self in running:
                        running.remove(self)
                        events.append(('end', self.args[1]))
                    return 0

            def wait(self):
                return 0

        def advance(dt):
            nonlocal now
            now += dt

        jobs = [([str(duration), str(i)], self.folder/f'{i}.log', self.folder/f'{i}.mp4')
                for i,duration in enumerate([25, 4, 1, 1, 1, 1, 1, 1])]
        with (patch.object(batch, 'configure_batch', return_value=15),
              patch.object(batch, '_cpu_times', side_effect=lambda: (now*95, now*100)),
              patch('time.sleep', side_effect=advance),
              patch('time.monotonic', side_effect=lambda: now),
              patch.object(subprocess, 'Popen', Capture),
              patch.object(subprocess, 'BELOW_NORMAL_PRIORITY_CLASS', 0, create=True),
              patch.object(subprocess, 'CREATE_NO_WINDOW', 0, create=True)):
            batch.run_captures(jobs, jobs=2)
        self.assertEqual(events[:4], [('start', '0'), ('start', '1'), ('end', '1'), ('start', '2')])
        self.assertEqual(events[-1], ('end', '0'))
        self.assertEqual(len(events), 16)

    def test_temporary_preserves_edit(self):
        first, second = self.folder/'a.anim', self.folder/'b.map'
        with ExitStack() as stack:
            ExportDance.temporary(stack, first, b'keys')
            ExportDance.temporary(stack, second, b'map')
            second.write_bytes(b'edited')
        self.assertFalse(first.exists())
        self.assertEqual(second.read_bytes(), b'edited')

    def test_saugu_titles_preserve_sync_and_embed_full_source_list(self):
        import SauguTitles
        credit = self.folder/'VideoCredits_SAUGU_LiYuMoXi.txt'
        credit.write_text('SAUGU, 危機\n镜头制作：黎雨沫曦\nhttps://example.org/source', encoding='utf-8')
        def encode(ffmpeg, args, out):
            graph = args[args.index('-filter_complex')+1]
            self.assertIn('atrim=start_sample=30870', graph)
            self.assertIn('atrim=end_sample='+str(14443*735), graph)
            self.assertNotIn('tpad', graph)
            self.assertNotIn('scale=', graph)
            self.assertIn('fontsize=192:', graph)
            self.assertIn(f'gte(t,{14222/60})', graph)
            for label in ('FREELY TOMORROW', 'SAUGU, 危機', '黎雨沫曦', '初音ミク'):
                self.assertIn(label, graph)
            self.assertIn('comment='+SauguTitles.notes(self.folder), args)
            out.write_bytes(b'cut')

        with (patch.object(ExportDance, 'encode_h264', side_effect=encode),
              patch.object(ExportDance, 'verify') as check):
            ExportDance.join('ffmpeg', [('take.mp4',48,14491)], self.output, 'song.wav',
                             30870, saugu_source=self.folder, height=2160, last_cut=14210)
            self.assertEqual(check.call_args.args[1], 14443)
            self.assertEqual(check.call_args.kwargs['height'], 2160)
        saved = (self.folder/'clip-Credits.txt').read_text(encoding='utf-8-sig')
        self.assertEqual(saved, SauguTitles.notes(self.folder))

    def test_native_targets_and_4k_validation(self):
        volume = {'temporalAA':{'renderScale':.5,'sampleCount':41},'bloom':{'levels':4}}
        ExportDance.native_targets({'levels':[{'components':[volume]}]})
        self.assertEqual(volume['temporalAA'], {'renderScale':1.,'sampleCount':41})
        self.assertEqual(volume['bloom'], {'levels':4})
        ExportDance.check_targets('Video capture: scene RT 3840x2160, display 3840x2160',2160)
        with self.assertRaises(ValueError):
            ExportDance.check_targets('Video capture: scene RT 1920x1080, display 3840x2160',2160)
        info = {b'vide': (b'avc1',60000,100,[(100,1000)],100,60,(1920,1080))}
        with patch.object(ExportDance,'tracks',return_value=info):
            ExportDance.verify(self.output,100)
            with self.assertRaises(ValueError):
                ExportDance.verify(self.output,100,height=2160)

    @unittest.skipUnless(sys.platform == 'win32','Windows affinity and process flags')
    def test_staggered_captures_share_the_same_process_mask(self):
        # The children only read their own affinity. No engine, video or
        # render mutex is needed to check inheritance and separate logs.
        script = ('import ctypes as c; k=c.WinDLL("kernel32"); '
                  'a=c.c_size_t(); b=c.c_size_t(); '
                  'assert k.GetProcessAffinityMask(c.c_void_p(-1),c.byref(a),c.byref(b)); print(a.value)')
        commands = [([sys.executable, '-c', script], self.folder/f'{i}.log', self.folder/f'{i}.mp4')
                    for i in (1,2)]
        with patch.object(batch, '_cpu_times', side_effect=[(i*95,i*100) for i in range(100)]):
            stats = batch.run_captures(commands)
        self.assertTrue(stats)
        for _,log,_ in commands:
            self.assertEqual(int(log.read_text()),batch.configure_batch())


if __name__ == "__main__":
    unittest.main()
