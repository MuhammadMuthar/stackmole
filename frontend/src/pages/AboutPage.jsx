// AboutPage.jsx - live numbers from the engine and a short explanation.
// Owner: Member 1 - Muhammad Muthar
// Useful in the viva: it shows the index sizes, cache hits, memory and merges live.

import { useEffect, useState } from "react";
import { getStats, mergeNow } from "../api.js";
import QueryReplay from "../components/QueryReplay.jsx";

function Stat({ label, value, note }) {
  return (
    <div className="stat">
      <div className="stat-value">{value}</div>
      <div className="stat-label">{label}</div>
      {note && <div className="stat-note">{note}</div>}
    </div>
  );
}

const PIPELINE = [
  ["Posts.xml", "Stack Exchange dump, streamed row by row"],
  ["Documents", "question + all answers = one document"],
  ["Lexicon", "word → word ID (hash map)"],
  ["Forward index", "document → words + hit lists"],
  ["Inverted index", "word → sorted posting list"],
  ["Barrels", "inverted index split by word-ID range"],
];

export default function AboutPage() {
  const [stats, setStats] = useState(null);
  const [error, setError] = useState(null);
  const [message, setMessage] = useState(null);

  const load = () => getStats().then(setStats).catch((e) => setError(e.message));
  useEffect(() => {
    load();
    const timer = setInterval(load, 3000);
    return () => clearInterval(timer);
  }, []);

  async function merge() {
    const result = await mergeNow();
    setMessage(result.started ? "Merge started in the background…" : "Nothing to merge.");
    load();
  }

  return (
    <div className="about-page">
      <h1>How it works</h1>
      <QueryReplay />
      <div className="pipeline">
        {PIPELINE.map(([name, text], i) => (
          <div key={name} className="pipeline-step">
            <div className="pipeline-number">{i + 1}</div>
            <b>{name}</b>
            <span>{text}</span>
          </div>
        ))}
      </div>

      {error && <p className="error">{error}</p>}
      {stats && (
        <>
          <h2>The index right now</h2>
          <div className="stats-grid">
            <Stat label="documents" value={stats.documents.toLocaleString()} />
            <Stat label="distinct words (lexicon)" value={stats.vocabulary.toLocaleString()} />
            <Stat label="barrels" value={stats.barrels} note={`${stats.barrels_disk_mb} MB on disk`} />
            <Stat label="average words per document" value={stats.average_document_words} />
            <Stat label="memory used by the server" value={stats.memory_mb ? `${stats.memory_mb} MB` : "–"} note="limit: 2 GB" />
            <Stat label="start-up time" value={`${stats.load_seconds} s`} />
            <Stat label="posting lists in LRU cache" value={stats.postings_cache.size}
                  note={`${stats.postings_cache.hits} hits · ${stats.postings_cache.misses} misses`} />
            <Stat label="words in autocomplete trie" value={stats.autocomplete_words.toLocaleString()} />
            <Stat label="different past queries" value={stats.logged_queries.toLocaleString()} />
            <Stat label="semantic word vectors" value={stats.semantic_available ? stats.semantic_words.toLocaleString() : "not installed"} />
          </div>

          <h2>New documents</h2>
          <div className="card merge-card">
            <p>
              <b>{stats.indexed_in_barrels.toLocaleString()}</b> documents are in the barrels and{" "}
              <b>{stats.pending_in_memory}</b> new ones are waiting in the in-memory index.
              {stats.merging_now && " A merge is running now."}
            </p>
            {stats.last_merge && !stats.last_merge.error && (
              <p className="muted">
                Last merge at {stats.last_merge.at}: {stats.last_merge.documents} documents, barrels{" "}
                {stats.last_merge.barrels_rewritten.join(", ")} rewritten in {stats.last_merge.seconds} s.
              </p>
            )}
            {stats.last_merge?.error && <p className="error">Last merge failed: {stats.last_merge.error}</p>}
            <button className="primary" onClick={merge} disabled={stats.pending_in_memory === 0 || stats.merging_now}>
              Merge into barrels now
            </button>
            {message && <span className="muted"> {message}</span>}
          </div>

          {stats.build && stats.build.documents && (
            <>
              <h2>Dataset</h2>
              <div className="stats-grid">
                <Stat label="rows in Posts.xml" value={stats.build.rows_read.toLocaleString()} />
                <Stat label="questions (documents) at build" value={stats.build.documents.toLocaleString()} />
                <Stat label="median words per document" value={stats.build.median_words} note="requirement: ≥ 100" />
                <Stat label="full build time" value={`${stats.build.build_seconds} s`} />
              </div>
            </>
          )}
        </>
      )}
    </div>
  );
}
