// DocumentModal.jsx - shows the full question and its answers in a pop-up.
// Owner: Member 1 - Muhammad Muthar

import { useEffect, useState } from "react";
import { getDocument } from "../api.js";

export default function DocumentModal({ docId, onClose }) {
  const [doc, setDoc] = useState(null);
  const [error, setError] = useState(null);

  useEffect(() => {
    getDocument(docId).then(setDoc).catch((e) => setError(e.message));
    const onKey = (e) => e.key === "Escape" && onClose();
    window.addEventListener("keydown", onKey);
    return () => window.removeEventListener("keydown", onKey);
  }, [docId, onClose]);

  return (
    <div className="modal-backdrop" onClick={onClose}>
      <div className="modal" onClick={(e) => e.stopPropagation()} role="dialog" aria-modal="true">
        <button className="modal-close" onClick={onClose} aria-label="Close">×</button>
        {error && <p className="error">{error}</p>}
        {!doc && !error && <p className="muted">Loading…</p>}
        {doc && (
          <>
            <h2>{doc.title}</h2>
            <div className="tags">{doc.tags.map((t) => <span key={t} className="tag">{t}</span>)}</div>
            <p className="modal-body">{doc.body}</p>
            {doc.answers.length > 0 && <h4>{doc.answers.length} answers</h4>}
            {doc.answers.map((answer, i) => (
              <div key={i} className={`modal-answer ${i === 0 && doc.accepted ? "accepted-answer" : ""}`}>
                {i === 0 && doc.accepted && <div className="accepted-label">✓ Accepted answer</div>}
                {answer}
              </div>
            ))}
            <p className="attribution">
              {doc.post_id ? (
                <>
                  Original:{" "}
                  <a href={`https://softwareengineering.stackexchange.com/questions/${doc.post_id}`} target="_blank" rel="noreferrer">
                    softwareengineering.stackexchange.com/questions/{doc.post_id}
                  </a>{" "}
                  · {doc.license}
                </>
              ) : (
                doc.license
              )}
            </p>
          </>
        )}
      </div>
    </div>
  );
}
