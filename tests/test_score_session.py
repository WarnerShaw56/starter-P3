"""Play two rounds in one process and check that a failed score write can recover."""
import os
import subprocess
import sys
import tempfile
import time
from pathlib import Path


def wait_for_frame(process, log, marker, start=0):
    deadline = time.monotonic() + 4
    while time.monotonic() < deadline:
        frame_log = log.read_bytes()
        if frame_log.find(marker, start) != -1:
            return
        if process.poll() is not None:
            break
        time.sleep(0.02)
    raise AssertionError(f"Missing {marker!r}; last output: {log.read_bytes()[-500:]!r}")


def play_two_rounds(game, load_failed=False, blocked_through_restart=False):
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        scores = root / "highscores.txt"
        blocker = root / "highscores.txt.tmp"
        old_scores = b"420\n1200\n"
        if load_failed:
            scores.mkdir()
        else:
            scores.write_bytes(old_scores)
            blocker.write_bytes(b"reserved")

        log = root / "game.log"
        with log.open("wb") as output:
            process = subprocess.Popen([game], cwd=root, stdin=subprocess.PIPE,
                                       stdout=output, stderr=subprocess.STDOUT)
            try:
                wait_for_frame(process, log, b"Playing")
                # Every piece stays in the centre. No rows can clear and each
                # completed game earns exactly zero, regardless of its random draws.
                process.stdin.write(b" " * 24)
                process.stdin.flush()
                wait_for_frame(process, log, b"Game Over")
                if load_failed:
                    assert scores.is_dir()
                    scores.rmdir()
                    scores.write_bytes(old_scores)
                else:
                    assert scores.read_bytes() == old_scores
                    assert blocker.read_bytes() == b"reserved"
                    if not blocked_through_restart:
                        blocker.unlink()

                start = log.stat().st_size
                process.stdin.write(b"r")
                process.stdin.flush()
                wait_for_frame(process, log, b"Playing", start)
                if blocked_through_restart:
                    # The next top-out must retry even with no restart or quit key.
                    assert scores.read_bytes() == old_scores
                    blocker.unlink()
                else:
                    assert scores.read_bytes() == b"1200\n420\n0\n", scores.read_bytes()
                start = log.stat().st_size
                process.stdin.write(b" " * 24)
                process.stdin.flush()
                wait_for_frame(process, log, b"Game Over", start)
                expected = b"1200\n420\n0\n0\n"
                assert scores.read_bytes() == expected, scores.read_bytes()

                process.communicate(input=b"q", timeout=4)
                assert process.returncode == 0, log.read_bytes()[-500:]
            finally:
                if process.poll() is None:
                    process.kill()
                process.wait()
                process.stdin.close()

        assert b"Final score: 0" in log.read_bytes()
        assert b"High scores could not be saved" not in log.read_bytes()
        assert scores.read_bytes() == expected, scores.read_bytes()
        assert not blocker.exists()


def rejected_paths_still_allow_play(game):
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        scores = root / "highscores.txt"
        original = root / "original.txt"
        original.write_bytes(b"420\n")
        for kind in ("link", "pipe", "oversize"):
            if kind == "link":
                scores.symlink_to(original)
            elif kind == "pipe":
                os.mkfifo(scores)
            else:
                with scores.open("wb") as out:
                    out.truncate(32 * 1024 * 1024 + 1)

            result = subprocess.run([game], cwd=folder, input=b"prq", capture_output=True,
                                    timeout=4, check=True)
            for marker in (b"Playing", b"Paused", b"Scores in memory only", b"Final score: 0"):
                assert marker in result.stdout, (kind, marker)
            assert not result.stderr, result.stderr
            if kind == "link":
                assert scores.is_symlink() and original.read_bytes() == b"420\n"
            elif kind == "pipe":
                assert scores.is_fifo()
            else:
                assert scores.stat().st_size == 32 * 1024 * 1024 + 1
            assert not (root / "highscores.txt.tmp").exists()
            scores.unlink()


if __name__ == "__main__":
    executable = Path(sys.argv[1]).resolve()
    play_two_rounds(executable)
    play_two_rounds(executable, blocked_through_restart=True)
    play_two_rounds(executable, load_failed=True)
    rejected_paths_still_allow_play(executable)
