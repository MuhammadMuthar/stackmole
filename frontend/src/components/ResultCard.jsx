// ResultCard.jsx - one search result.
// Owner: Member 1 - Muhammad Muthar
//
// The server sends text as small pieces: [{text: "...", hit: true/false}].
// Pieces with hit = true are query words and are shown highlighted.

export function Highlighted({ segments }) {
  return segments.map((s, i) => (s.hit ? <mark key={i}>{s.text}</mark> : <span key={i}>{s.text}</span>));
}

function formatNumber(n) {
  if (n >= 1_000_000) return `${(n / 1_000_000).toFixed(1)}M`;
  if (n >= 1_000) return `${(n / 1_000).toFixed(n >= 10_000 ? 0 : 1)}k`;
  return String(n);
}

// `index` is the card's place on the page: the first 10 rise in one after another.
export default function ResultCard({ result, index = 0, onPreview, onTag }) {
  const fromUser = result.source === "user";
  return (
    <article className={`result ${index < 10 ? "rise" : ""}`} style={{ "--i": index }}>
      <div className="result-url">
        {fromUser ? (
          <span className="badge-user">Added by a user</span>
        ) : (
          <span>softwareengineering.stackexchange.com › questions › {result.url.split("/").pop()}</span>
        )}
        {!result.matched_all && <span className="badge-partial" title="Contains some, not all, of your words">partial match</span>}
      </div>

      <h3 className="result-title">
        {fromUser ? (
          <button className="link-button" onClick={() => onPreview(result.doc_id)}>
            <Highlighted segments={result.title_segments} />
          </button>
        ) : (
          <a href={result.url} target="_blank" rel="noreferrer">
            <Highlighted segments={result.title_segments} />
          </a>
        )}
      </h3>

      <p className="snippet">
        <Highlighted segments={result.snippet} />
      </p>

      <div className="result-footer">
        <div className="tags">
          {result.tags.map((tag) => (
            <button key={tag} className="tag" onClick={() => onTag(tag)}>{tag}</button>
          ))}
        </div>
        <div className="meta">
          <span title="Votes">▲ {result.votes}</span>
          <span title="Views">{formatNumber(result.views)} views</span>
          <span className={result.accepted ? "accepted" : ""} title="Answers">
            {result.accepted ? "✓ " : ""}{result.answer_count} {result.answer_count === 1 ? "answer" : "answers"}
          </span>
          {result.created && <span>{result.created}</span>}
          <button className="link-button preview" onClick={() => onPreview(result.doc_id)}>Preview</button>
        </div>
      </div>

      <div className="attribution">
        {fromUser ? result.license : (
          <>
            {result.owner_url ? <a href={result.owner_url} target="_blank" rel="noreferrer">user {result.owner}</a>
              : result.owner || "anonymous"}{" "}
            · {result.license} · score {result.relevance}
          </>
        )}
      </div>
    </article>
  );
}
