// Pagination.jsx - "‹ 1 2 3 … ›" links under the results.
// Owner: Member 1 - Muhammad Muthar

export default function Pagination({ page, pages, onPage }) {
  if (pages <= 1) return null;
  const shown = [];
  const first = Math.max(1, Math.min(page - 4, pages - 9));
  for (let p = first; p <= Math.min(pages, first + 9); p++) shown.push(p);

  return (
    <nav className="pagination" aria-label="Pages">
      <button disabled={page === 1} onClick={() => onPage(page - 1)}>‹ Previous</button>
      {shown.map((p) => (
        <button key={p} className={p === page ? "current" : ""} onClick={() => onPage(p)}>{p}</button>
      ))}
      <button disabled={page === pages} onClick={() => onPage(page + 1)}>Next ›</button>
    </nav>
  );
}
