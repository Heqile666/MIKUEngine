"""Resource limits shared by the Windows MMD capture, probe and encoding scripts.

Call configure_batch() before importing numerical libraries or preparing assets.
run_batch() and encode_h264() also configure their caller on first use. Only
child batches are serialized. A batch may capture independent camera cuts in
parallel within a shared CPU budget.
"""
import ctypes
from contextlib import contextmanager
from functools import lru_cache
import os
from pathlib import Path
import subprocess
import sys
import time
from tempfile import TemporaryDirectory


@lru_cache(maxsize=1)
def _kernel():
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    handle = ctypes.c_void_p
    mask = ctypes.POINTER(ctypes.c_size_t)
    k.GetCurrentProcess.restype = handle
    k.GetProcessAffinityMask.argtypes = [handle, mask, mask]
    k.SetProcessAffinityMask.argtypes = [handle, ctypes.c_size_t]
    k.SetPriorityClass.argtypes = [handle, ctypes.c_uint32]
    k.CreateMutexW.argtypes = [handle, ctypes.c_int, ctypes.c_wchar_p]
    k.CreateMutexW.restype = handle
    k.WaitForSingleObject.argtypes = [handle, ctypes.c_uint32]
    k.WaitForSingleObject.restype = ctypes.c_uint32
    k.ReleaseMutex.argtypes = [handle]
    k.CloseHandle.argtypes = [handle]
    return k


@lru_cache(maxsize=1)
def configure_batch():
    """Limit this process and descendants to MIKU_CPUS logical CPUs (default 4)."""
    count = int(os.environ.get("MIKU_CPUS", "4"))
    if count < 1:
        raise ValueError("MIKU_CPUS must be positive")
    k = _kernel()
    process = k.GetCurrentProcess()
    allowed, system = ctypes.c_size_t(), ctypes.c_size_t()
    if not k.GetProcessAffinityMask(process, ctypes.byref(allowed), ctypes.byref(system)):
        raise ctypes.WinError(ctypes.get_last_error())
    # Preserve existing restrictions and leave the first logical CPUs for the UI.
    mask = allowed.value
    while mask.bit_count() > count:
        mask &= mask - 1
    if not mask or not k.SetProcessAffinityMask(process, mask):
        raise ctypes.WinError(ctypes.get_last_error())
    if not k.SetPriorityClass(process, subprocess.BELOW_NORMAL_PRIORITY_CLASS):
        raise ctypes.WinError(ctypes.get_last_error())
    os.environ["OPENBLAS_NUM_THREADS"] = os.environ["OMP_NUM_THREADS"] = "1"
    return mask


@contextmanager
def _job_slot():
    configure_batch()
    k = _kernel()
    mutex = k.CreateMutexW(None, False, r"Local\MikuEngine.MmdBatch")
    if not mutex:
        raise ctypes.WinError(ctypes.get_last_error())
    try:
        # WAIT_ABANDONED also gives ownership if a previous script was killed.
        if k.WaitForSingleObject(mutex, 0xffffffff) not in (0, 0x80):
            raise ctypes.WinError(ctypes.get_last_error())
        try:
            yield
        finally:
            k.ReleaseMutex(mutex)
    finally:
        k.CloseHandle(mutex)


def _run(argv, **kwargs):
    kwargs.setdefault("check", True)
    kwargs["creationflags"] = (kwargs.get("creationflags", 0) |
                               subprocess.BELOW_NORMAL_PRIORITY_CLASS | subprocess.CREATE_NO_WINDOW)
    return subprocess.run(list(map(str, argv)), **kwargs)


def run_batch(argv, *, log=None, output=None, **kwargs):
    """Run a single job. Check an optional output before opening the log under lock."""
    with _job_slot():
        if output is not None and Path(output).exists():
            raise FileExistsError(output)
        if log is None:
            return _run(argv, **kwargs)
        with Path(log).open("wb") as stream:
            return _run(argv, stdout=stream, stderr=subprocess.STDOUT, **kwargs)


def _cpu_times():
    """Windows cumulative idle and elapsed processor time across the machine."""
    idle, kernel, user = (ctypes.c_ulonglong() for _ in range(3))
    if not _kernel().GetSystemTimes(ctypes.byref(idle), ctypes.byref(kernel), ctypes.byref(user)):
        raise ctypes.WinError(ctypes.get_last_error())
    return idle.value, kernel.value + user.value


def _budget_mask(mask, usage, ceiling):
    # Reserve headroom for a burst of foreground activity. A busy machine
    # gradually collapses to one logical CPU shared by the whole batch.
    allowed = 1 if usage >= ceiling-7 else (2 if usage >= ceiling-15 else mask.bit_count())
    while mask.bit_count() > allowed:
        mask &= mask-1
    return mask


def run_captures(commands, *, ceiling=70, jobs=6):
    """Keep up to six independent captures running under one global batch lock.

    Each entry is (argv, log, output). The subprocesses share the parent's CPU
    budget. A high host load reduces their affinity, never another app's.
    """
    if not commands or not 1 <= jobs <= 6 or not 20 <= ceiling <= 100:
        raise ValueError("Expected captures, one to six workers and a CPU ceiling of 20..100")
    paths = [Path(p).resolve() for _, log, output in commands for p in (log, output)]
    if len(set(paths)) != len(paths):
        raise ValueError("Every capture needs distinct log and output paths")
    with _job_slot():
        mask = configure_batch()
        for _, _, output in commands:
            if Path(output).exists():
                raise FileExistsError(output)
        processes, stats = [], []
        launched = 0
        try:
            idle, total = _cpu_times()
            active = mask
            last_launch = -float('inf')
            cooldown = 0
            while launched < len(commands) or processes:
                # Refill a free slot without waiting for the longest take. Fail
                # before launching further work, but let running captures finish.
                for p in processes[:]:
                    result = p.poll()
                    if result is not None:
                        processes.remove(p)
                        if result:
                            raise subprocess.CalledProcessError(result, p.args)
                if launched == len(commands) and not processes:
                    break
                time.sleep(.25)
                i, t = _cpu_times()
                if t <= total:
                    continue
                usage = 100.*(1.-(i-idle)/(t-total))
                idle, total = i, t
                launch_limit = max(ceiling*.5, ceiling-20)
                if usage >= launch_limit:
                    cooldown = 15
                else:
                    cooldown = max(0, cooldown-1)
                budget = _budget_mask(mask, usage, ceiling)
                if cooldown:
                    while budget.bit_count() > 6:
                        budget &= budget-1
                # Stagger asset loading. Do not start new work while the host
                # is busy, and do not change the masks of unrelated processes.
                now = time.monotonic()
                if (launched < len(commands) and len(processes) < jobs and not cooldown and
                        usage < launch_limit and now-last_launch >= 2.):
                    argv, log, _ = commands[launched]
                    with Path(log).open('wb') as stream:
                        child = subprocess.Popen(list(map(str, argv)), stdout=stream, stderr=subprocess.STDOUT,
                            creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS | subprocess.CREATE_NO_WINDOW)
                        processes.append(child)
                    launched += 1
                    last_launch = now
                if budget != active:
                    for p in processes:
                        if p.poll() is not None:
                            continue
                        if not _kernel().SetProcessAffinityMask(ctypes.c_void_p(int(p._handle)), budget):
                            if p.poll() is None:
                                raise ctypes.WinError(ctypes.get_last_error())
                    active = budget
                stats.append(round(usage, 1))
                if len(stats) % 80 == 0:
                    print('Host CPU %g%%, peak %g%%, capture CPUs %d' %
                          (stats[-1], max(stats), active.bit_count()), flush=True)
        finally:
            for p in processes:
                p.wait()
        return stats


def encode_h264(ffmpeg, input_args, output):
    """Encode one replayable input including its filters. Return the encoder used.

    Example: encode_h264(ffmpeg, ["-i", source, "-vf", filters, "-an", "-r", 60], dest)
    """
    output = Path(output)
    args = [ffmpeg, "-nostdin", "-hide_banner", "-loglevel", "error", "-xerror", "-n",
            "-threads", 2, "-filter_threads", 2, "-filter_complex_threads", 2,
            *input_args, "-pix_fmt", "yuv420p", "-g", 120]
    with _job_slot():
        if output.exists():
            raise FileExistsError(output)
        # Never publish a partial file or destroy a previous export on a failed retry.
        with TemporaryDirectory(dir=output.parent, prefix=".mmd-") as temp:
            path = Path(temp) / output.name
            encoder = "h264_nvenc"
            try:
                _run([*args, "-c:v", encoder, "-preset", "p4", "-rc", "vbr", "-cq", 16,
                      "-b:v", 0, path], stderr=subprocess.PIPE)
            except subprocess.CalledProcessError as exc:
                error = exc.stderr.decode("utf-8", errors="replace")
                # A missing source or a broken filter also fails with x264.
                if not any(word in error.lower() for word in ("nvenc", "cuda", "nvidia")):
                    sys.stderr.write(error)
                    raise
                print(error.rstrip(), "\nRetrying with libx264 (2 threads)", file=sys.stderr)
                path.unlink(missing_ok=True)
                encoder = "libx264"
                _run([*args, "-c:v", encoder, "-preset", "veryfast", "-crf", 15,
                      "-threads", 2, path])
            path.rename(output)
    return encoder
