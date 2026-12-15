// AddPage.jsx - add new documents while the engine is running.
// Owner: Member 1 - Muhammad Muthar
//
// Three ways (as the project requires): fill in the form, or upload .json / .txt
// files, or .xml files in the dataset's own format (drag and drop works).
// The server indexes them in a few milliseconds; they are searchable at once.

import { useCallback, useState } from "react";
import { navigate } from "../App.jsx";
import { addDocument, uploadFile } from "../api.js";
import Celebration from "../components/Celebration.jsx";
import { emitMood } from "../lib/motion.js";

const JSON_EXAMPLE = `[
  {
    "title": "How do I version a REST API?",
    "tags": ["rest", "api-design"],
    "body": "Should the version go in the URL or a header?",
    "answers": ["Put it in the URL, e.g. /v2/users ..."]
  },
  {
    "Title": "Same idea, dataset format",
    "Body": "<p>HTML is fine here</p>",
    "Tags": "|rest|versioning|",
    "Score": 12, "ViewCount": 3400,
    "CreationDate": "2024-05-01T10:00:00"
  }
]`;

export default function AddPage() {
  const [form, setForm] = useState({ title: "", tags: "", body: "" });
  const [added, setAdded] = useState([]);
  const [error, setError] = useState(null);
  const [busy, setBusy] = useState(false);
  const [dragging, setDragging] = useState(false);
  const [shaking, setShaking] = useState(false);          // the drop area shakes after a failed upload
  const [celebration, setCelebration] = useState(null);  // {id, count, took_ms, new_words} while it plays
  const endCelebration = useCallback(() => setCelebration(null), []);

  // Success animation for a list of newly added documents (the API's "added" entries).
  function celebrate(entries) {
    if (entries.length === 0) return;
    setCelebration({
      id: Date.now(),
      count: entries.length,
      took_ms: Math.round(entries.reduce((sum, a) => sum + a.took_ms, 0) * 100) / 100,
      new_words: entries.reduce((sum, a) => sum + a.new_words, 0),
    });
    emitMood("celebrating");
  }

  const update = (field) => (e) => setForm({ ...form, [field]: e.target.value });

  async function submitForm(event) {
    event.preventDefault();
    setError(null);
    setBusy(true);
    try {
      const tags = form.tags.split(",").map((t) => t.trim()).filter(Boolean);
      const response = await addDocument({ title: form.title, body: form.body, tags });
      setAdded((list) => [...response.added, ...list]);
      celebrate(response.added);
      setForm({ title: "", tags: "", body: "" });
    } catch (e) {
      setError(e.message);
    } finally {
      setBusy(false);
    }
  }

  async function upload(files) {
    setError(null);
    setBusy(true);
    const uploaded = [];
    for (const file of files) {
      try {
        const response = await uploadFile(file);
        uploaded.push(...response.added);
        setAdded((list) => [...response.added.map((a) => ({ ...a, file: file.name })), ...list]);
      } catch (e) {
        setError(`${file.name}: ${e.message}`);
        setShaking(true);
      }
    }
    celebrate(uploaded);
    setBusy(false);
  }

  return (
    <div className="add-page">
      <h1>Add documents</h1>
      <p className="muted">
        New documents go into a small in-memory index and can be searched immediately.
        They are merged into the barrel files in the background later, so searching is never blocked.
      </p>

      {celebration && <Celebration key={celebration.id} summary={celebration} onDone={endCelebration} />}

      <div className="add-grid">
        <form className="card" onSubmit={submitForm}>
          <h2>Write a document</h2>
          <label>Title<input value={form.title} onChange={update("title")} placeholder="How do I …?" maxLength={300} /></label>
          <label>Tags <span className="muted">(comma separated)</span>
            <input value={form.tags} onChange={update("tags")} placeholder="python, testing" />
          </label>
          <label>Body<textarea value={form.body} onChange={update("body")} rows={7} placeholder="Describe the question…" /></label>
          <button className="primary" disabled={busy || (!form.title.trim() && !form.body.trim())}>
            {busy ? "Adding…" : "Add document"}
          </button>
        </form>

        <div className="card">
          <h2>Upload files</h2>
          <label
            className={`dropzone ${dragging ? "dragging" : ""} ${shaking ? "shake" : ""}`}
            onAnimationEnd={(e) => e.animationName === "shake" && setShaking(false)}
            onDragOver={(e) => { e.preventDefault(); setDragging(true); }}
            onDragLeave={() => setDragging(false)}
            onDrop={(e) => { e.preventDefault(); setDragging(false); upload([...e.dataTransfer.files]); }}
          >
            <input type="file" accept=".json,.xml,.txt" multiple onChange={(e) => upload([...e.target.files])} hidden />
            <b>Drop .json, .xml or .txt files here</b>
            <span className="muted">or click to choose</span>
          </label>
          <p className="muted small">
            <b>.txt</b>: first line is the title, the rest is the body. <b>.xml</b>: rows in the
            dataset's own Posts.xml format. <b>.json</b>: one document or a list, in our format or the
            dataset's (Title, Body, Tags, Score, ViewCount, CreationDate). Given votes, views and dates
            are used for ranking.
          </p>
          <pre className="code">{JSON_EXAMPLE}</pre>
        </div>
      </div>

      {error && <p className="error">{error}</p>}

      {added.length > 0 && (
        <div className="card">
          <h2>Added in this session</h2>
          <table className="added-table">
            <thead><tr><th>Doc ID</th><th>Title</th><th>Words</th><th>New words</th><th>Indexed in</th><th /></tr></thead>
            <tbody>
              {added.map((a) => (
                <tr key={a.doc_id}>
                  <td>{a.doc_id}</td>
                  <td>{a.title}{a.file && <span className="muted"> ({a.file})</span>}</td>
                  <td>{a.words}</td>
                  <td>{a.new_words}</td>
                  <td>{a.took_ms} ms</td>
                  <td>
                    <button className="link-button" onClick={() => navigate("/search", { q: a.title, page: 1, semantic: 0 })}>
                      Search it →
                    </button>
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </div>
  );
}
