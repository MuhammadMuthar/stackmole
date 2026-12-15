"""config.py - settings of the web API only (the engine's settings are in config.h).

Every value can be changed with an environment variable of the same name.
"""

import os
import tempfile

PROJECT_DIR = os.path.dirname(os.path.abspath(__file__))

# Vercel sets VERCEL=1.  There the project folder is read-only, so the index is
# built from the sample into the temporary folder when the server starts.
ON_VERCEL = bool(os.environ.get("VERCEL"))

_default_bin = os.path.join(PROJECT_DIR, "stackmole.exe" if os.name == "nt" else "stackmole")
_default_index = os.path.join(PROJECT_DIR, "index")
if ON_VERCEL:
    _default_bin = os.path.join(PROJECT_DIR, "bin", "stackmole-linux-x64")
    _default_index = os.path.join(tempfile.gettempdir(), "stackmole-index")

STACKMOLE_BIN = os.environ.get("STACKMOLE_BIN", _default_bin)
INDEX_DIR = os.environ.get("SE_INDEX_DIR", _default_index)

SAMPLE_DIR = os.path.join(PROJECT_DIR, "data", "sample")
FRONTEND_DIR = os.path.join(PROJECT_DIR, "frontend", "dist")

# Biggest file accepted by the upload page.  (Vercel itself stops requests above 4.5 MB.)
MAX_UPLOAD_BYTES = 20 * 1024 * 1024
