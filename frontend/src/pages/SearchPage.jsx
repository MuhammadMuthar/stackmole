// SearchPage.jsx - the home page (big search box) and the results page.
// Owner: Member 1 - Muhammad Muthar
//
// The query, page number and semantic switch are read from the address
// (#/search?q=...&page=...&semantic=...), so every results page has its own link.

import { useCallback, useEffect, useState } from "react";
import { navigate } from "../App.jsx";
import { search } from "../api.js";
import SearchBar from "../components/SearchBar.jsx";
import MoleHead from "../components/MoleHead.jsx";
import ResultCard from "../components/ResultCard.jsx";
import Pagination from "../components/Pagination.jsx";
import DocumentModal from "../components/DocumentModal.jsx";
import CountUp from "../components/CountUp.jsx";
import Skeleton from "../components/Skeleton.jsx";
import Expansions from "../components/Expansions.jsx";
import EmptyHole from "../components/EmptyHole.jsx";
import { emitMood } from "../lib/motion.js";
import { session } from "../lib/session.js";

const SKELETON_DELAY_MS = 150;     // placeholders only appear if the answer takes longer than this
const decimalsOf = (n) => (String(n).split(".")[1] || "").length;

const EXAMPLES = ["unit testing private methods", "git merge vs rebase", "microservices", "design patterns", "c++"];

export default function SearchPage({ params }) {
  const query = params.get("q") || "";
  const page = Number(params.get("page") || 1);
  const semantic = params.get("semantic") === "1";

  const [data, setData] = useState(null);
  const [loading, setLoading] = useState(false);
  const [slow, setSlow] = useState(false);          // true when the search has taken > 150 ms
  const [error, setError] = useState(null);
  const [previewId, setPreviewId] = useState(null);
  const closePreview = useCallback(() => setPreviewId(null), []);

  useEffect(() => {
    if (!query) {
      setData(null);
      return;
    }
    let cancelled = false;
    setLoading(true);
    setSlow(false);
    setError(null);
    session.lastQuery = query;
    emitMood("digging");
    const slowTimer = setTimeout(() => setSlow(true), SKELETON_DELAY_MS);
    const started = performance.now();
    search(query, page, semantic)
      .then((result) => {
        if (cancelled) return;
        setData({ ...result, roundTrip: performance.now() - started });
        emitMood(result.total === 0 ? "confused" : "cheering");
      })
      .catch((e) => {
        if (cancelled) return;
        setError(e.message);
        emitMood("idle");
      })
      .finally(() => {
        clearTimeout(slowTimer);
        if (!cancelled) { setLoading(false); setSlow(false); }
      });
    window.scrollTo(0, 0);
    return () => { cancelled = true; clearTimeout(slowTimer); };
  }, [query, page, semantic]);

  const go = (q, p = 1, s = semantic) => navigate("/search", { q, page: p, semantic: s ? 1 : 0 });

  if (!query) {
    return (
      <div className="home">
        <h1 className="home-title"><span className="logo-mark big"><MoleHead /></span>StackMole</h1>
        <p className="home-subtitle">Search the Software Engineering Stack Exchange archive</p>
        <SearchBar large semantic={semantic} onSemanticChange={(s) => navigate("/", s ? { semantic: 1 } : null)}
                   onSearch={(q) => go(q)} />
        <div className="examples">
          Try:{" "}
          {EXAMPLES.map((e) => (
            <button key={e} className="example" onClick={() => go(e)}>{e}</button>
          ))}
        </div>
      </div>
    );
  }

  return (
    <div className="results-page">
      <SearchBar initialQuery={query} semantic={semantic}
                 onSemanticChange={(s) => go(query, 1, s)} onSearch={(q) => go(q)} />

      {error && <p className="error">Could not search: {error}</p>}

      {data && (
        <div className={loading ? "results loading" : "results"}>
          <p className="results-info" aria-live="polite">
            <span className="sr-only">
              {data.total === 0 ? "No results" : `${data.total.toLocaleString()} results`}, {data.took_ms} ms on the server
            </span>
            <span aria-hidden="true">
              {data.total === 0 ? "No results" : <><CountUp value={data.total} /> results</>}
              {data.full_matches < data.total && data.full_matches > 0 &&
                <> (<CountUp value={data.full_matches} /> with all words)</>}
              <span className="timing"> · <CountUp value={data.took_ms} decimals={decimalsOf(data.took_ms)} /> ms on the server
                · <CountUp value={Math.round(data.roundTrip)} /> ms in total</span>
            </span>
          </p>

          {data.corrected && (
            <p className="notice" key={data.used_query}>
              Showing results for <s className="typo">{query}</s>{" "}
              <button className="link-button strong spell-new" onClick={() => go(data.used_query)}>{data.used_query}</button>
              {" "}— no document contains your spelling.
            </p>
          )}
          {data.missing_words.length > 0 && (
            <p className="notice">Not found anywhere: {data.missing_words.map((w) => <s key={w}>{w} </s>)}</p>
          )}
          {semantic && Object.keys(data.expansions).length > 0 && (
            <Expansions key={`${data.used_query}-${data.page}`} expansions={data.expansions} />
          )}
          {semantic && data.total > 0 && Object.keys(data.expansions).length === 0 && (
            <p className="notice muted">No similar words found for this query (or word vectors are not installed).</p>
          )}

          {loading && slow ? <Skeleton /> : data.results.map((result, i) => (
            <ResultCard key={`${data.page}-${result.doc_id}`} result={result} index={i}
                        onPreview={setPreviewId} onTag={(tag) => go(tag)} />
          ))}

          {data.total === 0 && (
            <div className="empty">
              <EmptyHole />
              <p>No documents match <b>{query}</b>.</p>
              <p className="muted">Check the spelling, use fewer words{semantic ? "" : ", or turn on semantic search"}.</p>
            </div>
          )}

          <Pagination page={data.page} pages={Math.min(data.pages, 100)} onPage={(p) => go(query, p)} />
        </div>
      )}
      {loading && <p className="sr-only" role="status">Searching…</p>}
      {!data && loading && slow && <Skeleton />}
      {previewId !== null && <DocumentModal docId={previewId} onClose={closePreview} />}
    </div>
  );
}
