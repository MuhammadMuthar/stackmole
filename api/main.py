"""main.py - the web API (FastAPI).  It passes every request on to the C++ engine.

Laptop:  uvicorn api.main:app --port 8000
Vercel:  vercel.json sends every /api/... request to this file.
"""

import os
import sys
import tempfile
from contextlib import asynccontextmanager
from typing import Any

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from fastapi import Body, FastAPI, File, HTTPException, Query, Request, UploadFile  # noqa: E402
from fastapi.responses import JSONResponse  # noqa: E402
from fastapi.staticfiles import StaticFiles  # noqa: E402

from api.engine_process import EngineError, EngineProcess  # noqa: E402
from config import FRONTEND_DIR, INDEX_DIR, MAX_UPLOAD_BYTES, ON_VERCEL, SAMPLE_DIR, STACKMOLE_BIN  # noqa: E402

engine = None


def get_engine():
    global engine
    if engine is None:
        engine = EngineProcess(STACKMOLE_BIN, INDEX_DIR, SAMPLE_DIR if ON_VERCEL else None)
    return engine


@asynccontextmanager
async def lifespan(app):
    global engine
    get_engine().start()
    yield
    engine.stop()
    engine = None


app = FastAPI(title="StackMole", lifespan=lifespan, docs_url="/docs", openapi_url="/api/openapi.json")


@app.exception_handler(EngineError)
def engine_error(request: Request, error: EngineError):
    return JSONResponse(status_code=error.status, content={"detail": error.message})


@app.get("/api/search")
def search(q: str = Query(max_length=1000), page: int = Query(1, ge=1, le=100000),
           size: int = Query(10, ge=1, le=50), semantic: bool = False):
    return get_engine().call("search", q=q, page=page, size=size, semantic=semantic)


@app.get("/api/autocomplete")
def autocomplete(q: str = Query("", max_length=1000)):
    return get_engine().call("suggest", q=q)


@app.get("/api/explain")
def explain(q: str = Query(max_length=1000)):
    return get_engine().call("explain", q=q)


@app.get("/api/documents/{doc_id}")
def get_document(doc_id: int):
    return get_engine().call("document", doc_id=doc_id)


@app.post("/api/documents")
def add_documents(documents: Any = Body()):
    return get_engine().call("add", documents=documents)


@app.post("/api/documents/upload")
def upload(file: UploadFile = File()):
    content = file.file.read(MAX_UPLOAD_BYTES + 1)
    if len(content) > MAX_UPLOAD_BYTES:
        raise HTTPException(413, "The file is too big")
    # The engine reads the file from disk, so save it for a moment.
    handle, path = tempfile.mkstemp()
    try:
        with os.fdopen(handle, "wb") as saved:
            saved.write(content)
        return get_engine().call("upload", filename=file.filename or "", path=path)
    finally:
        os.remove(path)


@app.post("/api/merge")
def merge():
    # Vercel may pause the server after a reply, so there we wait until the merge is done.
    return get_engine().call("merge", wait=ON_VERCEL)


@app.get("/api/stats")
def stats():
    return get_engine().call("stats")


# On a laptop this server also serves the React app.  On Vercel the CDN does that.
if os.path.isdir(FRONTEND_DIR) and not ON_VERCEL:
    app.mount("/", StaticFiles(directory=FRONTEND_DIR, html=True), name="frontend")
