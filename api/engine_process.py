"""engine_process.py - starts "stackmole serve" once and talks to it.

One JSON line goes to the engine's standard input and one JSON line comes back
(see programs/serve.h).  A lock makes sure that two web requests never mix
their lines.  If the engine stops, the next request starts it again.
"""

import json
import os
import shutil
import subprocess
import tempfile
import threading


class EngineError(Exception):
    """The engine refused a command; `status` is the HTTP status to send."""

    def __init__(self, status, message):
        super().__init__(message)
        self.status = status
        self.message = message


def runnable(program):
    """The program's path.  Windows drops the "may be run" flag of Linux files, so a project
    uploaded from Windows needs a copy that has the flag (the project folder is read-only)."""
    if os.name == "nt" or not os.path.exists(program) or os.access(program, os.X_OK):
        return program
    copy = os.path.join(tempfile.gettempdir(), os.path.basename(program))
    shutil.copyfile(program, copy)
    os.chmod(copy, 0o755)
    return copy


def build_sample_index(stackmole_bin, index_dir, sample_dir):
    """Build the small sample index (under a second) if index_dir has none yet."""
    if os.path.exists(os.path.join(index_dir, "lexicon.txt")):
        return
    # Build beside the final folder and rename, so a half-built index is never used.
    building = index_dir + ".building"
    shutil.rmtree(building, ignore_errors=True)
    shutil.rmtree(index_dir, ignore_errors=True)
    posts = os.path.join(sample_dir, "Posts_sample.xml.gz")
    subprocess.run([stackmole_bin, "build", posts, "--index-dir", building],
                   check=True, stdout=subprocess.DEVNULL)
    for name in ("glove_vectors.npy", "glove_vocab.txt"):       # word vectors for semantic search
        source = os.path.join(sample_dir, name)
        if os.path.exists(source):
            shutil.copy(source, building)
    os.rename(building, index_dir)


class EngineProcess:
    def __init__(self, stackmole_bin, index_dir, sample_dir=None):
        self.stackmole_bin = stackmole_bin
        self.index_dir = index_dir
        self.sample_dir = sample_dir        # set: build the sample index when there is none
        self.lock = threading.Lock()
        self.process = None

    def start(self):
        with self.lock:
            self._start()

    def _start(self):
        if self.process and self.process.poll() is None:
            return
        self.stackmole_bin = runnable(self.stackmole_bin)
        if self.sample_dir:
            build_sample_index(self.stackmole_bin, self.index_dir, self.sample_dir)
        self.process = subprocess.Popen(
            [self.stackmole_bin, "serve", "--index-dir", self.index_dir],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        if not self.process.stdout.readline():      # the engine prints {"ready": true}
            raise EngineError(503, "The search engine could not start. Has the index been built?")

    def call(self, command, **arguments):
        """Send one command and return its result, or raise EngineError."""
        line = json.dumps({"command": command, **arguments}, ensure_ascii=False) + "\n"
        with self.lock:
            self._start()
            try:
                self.process.stdin.write(line.encode("utf-8", errors="replace"))
                self.process.stdin.flush()
                answer = self.process.stdout.readline()
            except OSError:
                answer = b""
            if not answer:
                self._stop()
                raise EngineError(503, "The search engine stopped. Please try again.")
        reply = json.loads(answer.decode("utf-8", errors="replace"))
        if not reply.get("ok"):
            raise EngineError(reply.get("status", 500), reply.get("error", "Unknown engine error"))
        return reply["result"]

    def stop(self):
        with self.lock:
            self._stop()

    def _stop(self):
        if not self.process:
            return
        try:
            self.process.stdin.close()      # end of input: the engine finishes by itself
            self.process.wait(timeout=10)
        except (OSError, subprocess.TimeoutExpired):
            self.process.kill()
            self.process.wait()
        self.process.stdout.close()
        self.process = None
