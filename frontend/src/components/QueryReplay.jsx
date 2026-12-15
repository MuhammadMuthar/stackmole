// QueryReplay.jsx - "How your search is answered": a step-by-step animated replay of the
// visitor's last real search (or an example), built from GET /api/explain.
// Auto-plays (one step every few seconds) unless "reduce motion" is on; Back / Next / Replay
// and the numbered steps let you drive it by hand. The pictures are in ReplaySteps.jsx.

import { useEffect, useState } from "react";
import { explain } from "../api.js";
import { prefersReducedMotion } from "../lib/motion.js";
import { session } from "../lib/session.js";
import {
  BarrelStep, LexiconStep, PostingsStep, RankStep, TokenizeStep, captionFor,
} from "./ReplaySteps.jsx";

const EXAMPLE_QUERY = "binary search tree";
const STEP_MS = 3200;
const STEP_NAMES = ["Tokenizer", "Lexicon", "Barrels", "Posting lists", "Ranking"];

export default function QueryReplay() {
  const query = session.lastQuery || EXAMPLE_QUERY;
  const [info, setInfo] = useState(null);
  const [error, setError] = useState(null);
  const [step, setStep] = useState(0);
  const [playing, setPlaying] = useState(() => !prefersReducedMotion());

  useEffect(() => {
    let cancelled = false;
    explain(query).then((data) => !cancelled && setInfo(data)).catch((e) => !cancelled && setError(e.message));
    return () => { cancelled = true; };
  }, [query]);

  // auto-play: wait, go to the next step; stop after the last one
  useEffect(() => {
    if (!playing || !info) return;
    const timer = setTimeout(() => {
      if (step < STEP_NAMES.length - 1) setStep(step + 1);
      else setPlaying(false);
    }, STEP_MS);
    return () => clearTimeout(timer);
  }, [playing, step, info]);

  const last = STEP_NAMES.length - 1;
  const go = (n) => { setPlaying(false); setStep(n); };
  const replay = () => { setStep(0); setPlaying(!prefersReducedMotion()); };

  return (
    <section className="replay card" aria-labelledby="replay-title">
      <h2 id="replay-title">How your search is answered</h2>
      <p className="muted small">
        {session.lastQuery ? "Replaying your last search" : "Example query (search for something to see your own)"}:{" "}
        <b>“{query}”</b>
      </p>

      {error && <p className="error">{error}</p>}
      {!info && !error && <p className="muted">Loading…</p>}
      {info && info.words.length === 0 && <p className="muted">This query has no words to look up.</p>}
      {info && info.words.length > 0 && (
        <>
          <ol className="replay-steps">
            {STEP_NAMES.map((name, n) => (
              <li key={name}>
                <button className={n === step ? "current" : n < step ? "done" : ""} aria-current={n === step ? "step" : undefined}
                        onClick={() => go(n)}>
                  <span className="replay-no">{n + 1}</span> {name}
                </button>
              </li>
            ))}
          </ol>

          <div className="replay-stage" key={step}>
            {step === 0 && <TokenizeStep query={query} info={info} />}
            {step === 1 && <LexiconStep info={info} />}
            {step === 2 && <BarrelStep info={info} />}
            {step === 3 && <PostingsStep info={info} />}
            {step === 4 && <RankStep info={info} />}
          </div>
          <p className="replay-caption" aria-live="polite">{captionFor(step, info)}</p>

          <div className="replay-controls">
            <button onClick={() => go(Math.max(0, step - 1))} disabled={step === 0}>‹ Back</button>
            {step < last
              ? <button className="primary" onClick={() => go(step + 1)}>Next ›</button>
              : <button className="primary" onClick={replay}>↺ Replay</button>}
            {step < last && (
              <button onClick={() => setPlaying(!playing)} aria-pressed={playing}>{playing ? "Pause" : "Auto-play"}</button>
            )}
          </div>
        </>
      )}
    </section>
  );
}
