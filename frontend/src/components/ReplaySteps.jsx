// ReplaySteps.jsx - the five pictures of the "How a query is answered" animation.
// Each one gets the data of GET /api/explain and plays its own CSS animation when it appears
// (the parent gives it a new key for every step).  Colours: one per query word.

export const WORD_COLOURS = ["#c2410c", "#1f4fbf", "#1f7a46", "#7a55b5", "#8f5e00", "#0e7490"];
const colourOf = (k) => WORD_COLOURS[k % WORD_COLOURS.length];

function WordChip({ word, k, n }) {
  return (
    <span className="rs-chip" style={{ "--c": colourOf(k), "--k": k, "--n": n }}>{word}</span>
  );
}

// 1. the query text is cut into words
export function TokenizeStep({ query, info }) {
  const n = info.words.length;
  return (
    <div className="rs-tokenize">
      <div className="rs-raw">“{query}”</div>
      <div className="rs-arrow" aria-hidden="true">▼ tokenize()</div>
      <div className="rs-chips">
        {info.words.map((w, k) => <WordChip key={k} word={w.word} k={k} n={n} />)}
      </div>
    </div>
  );
}

// 2. every word is looked up in the lexicon and becomes a word ID
export function LexiconStep({ info }) {
  return (
    <div className="rs-lexicon">
      {info.words.map((w, k) => (
        <div key={k} className="rs-row" style={{ "--k": k }}>
          <WordChip word={w.word} k={k} n={1} />
          <span className="rs-link" aria-hidden="true" />
          {w.word_id >= 0
            ? <><span className="rs-id">word ID {w.word_id}</span>
                <span className="muted small">in {w.df.toLocaleString()} documents</span></>
            : <span className="rs-id rs-missing">not in the lexicon (−1)</span>}
        </div>
      ))}
    </div>
  );
}

// 3. the grid of all barrels; the ones holding our words light up
export function BarrelStep({ info }) {
  const lit = new Map();                         // barrel number -> index of the word that lives there
  info.words.forEach((w, k) => { if (w.barrel >= 0 && !lit.has(w.barrel)) lit.set(w.barrel, k); });
  return (
    <div className="rs-barrels-wrap">
      <div className="rs-barrels" role="img" aria-label={`${info.num_barrels} barrels`}>
        {Array.from({ length: info.num_barrels }, (_, b) => (
          <span key={b} className={lit.has(b) ? "rs-barrel lit" : "rs-barrel"}
                style={lit.has(b) ? { "--c": colourOf(lit.get(b)), "--k": lit.get(b) } : undefined}>{b}</span>
        ))}
      </div>
      <ul className="rs-legend">
        {info.words.map((w, k) => (
          <li key={k}><span className="rs-dot" style={{ background: colourOf(k) }} aria-hidden="true" />
            <b>{w.word}</b> → {w.barrel >= 0 ? `barrel ${w.barrel}` : "no barrel (unknown word)"}</li>
        ))}
      </ul>
    </div>
  );
}

// 4. the posting lists as bars (shortest first), then what is left after the intersection
export function PostingsStep({ info }) {
  const order = info.words.map((w, k) => ({ ...w, k })).sort((a, b) => a.postings - b.postings);
  const widest = Math.max(1, ...order.map((w) => w.postings));
  const bar = (count) => (count ? Math.max(0.02, count / widest) : 0);
  return (
    <div className="rs-postings">
      {order.map((w, i) => (
        <div key={w.k} className="rs-bar-row" style={{ "--i": i }}>
          <span className="rs-bar-label"><b>{w.word}</b> <span className="muted small">{i === 0 ? "shortest, walked first" : ""}</span></span>
          <span className="rs-bar-track">
            <span className="rs-bar" style={{ "--w": bar(w.postings), background: colourOf(w.k) }} />
          </span>
          <span className="rs-bar-count">{w.postings.toLocaleString()} docs</span>
        </div>
      ))}
      <div className="rs-bar-row rs-merge" style={{ "--i": order.length }}>
        <span className="rs-bar-label"><b>in all lists</b></span>
        <span className="rs-bar-track">
          <span className="rs-bar rs-bar-result" style={{ "--w": bar(info.full_matches) }} />
        </span>
        <span className="rs-bar-count">{info.full_matches.toLocaleString()} docs</span>
      </div>
    </div>
  );
}

// 5. the best results fall into a ranked list
export function RankStep({ info }) {
  if (info.top.length === 0) return <p className="muted">No document matches, so there is nothing to rank.</p>;
  const best = Math.max(0.0001, ...info.top.map((t) => t.score));
  return (
    <ol className="rs-rank">
      {info.top.map((hit, i) => (
        <li key={hit.doc_id} style={{ "--i": i }}>
          <span className="rs-rank-no">{i + 1}</span>
          <span className="rs-rank-title">{hit.title}</span>
          <span className="rs-rank-score">
            <span className="rs-score-bar" style={{ "--w": Math.max(0.05, hit.score / best) }} />
            {hit.score}
          </span>
        </li>
      ))}
    </ol>
  );
}

// One line under each picture: which data structure did the work here?
export function captionFor(step, info) {
  const firstFound = info.words.find((w) => w.barrel >= 0);
  switch (step) {
    case 0: return "The tokenizer lower-cases the text and cuts it into words (c++ and node.js stay whole).";
    case 1: return "The lexicon is a hash map: each word is found in O(1) and gives its word ID.";
    case 2: return firstFound
      ? `Binary search over the barrel boundaries finds barrel ${firstFound.barrel} for “${firstFound.word}”: only that file is read.`
      : "None of these words exist, so no barrel has to be read.";
    case 3: return "Posting lists are sorted by document ID. The shortest list is walked first and the others are skipped through, so only documents containing every word remain.";
    default: return "Each document gets one score (BM25 relevance + word proximity + votes, views and age); a partial sort picks the best ones.";
  }
}
