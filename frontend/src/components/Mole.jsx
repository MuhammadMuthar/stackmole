// Mole.jsx - our own mascot: a little mole miner with a helmet lamp, drawn as inline SVG.
// It faces right; the cursor pet flips it with CSS when it walks left.
// `mood` ("idle" | "digging" | "cheering" | "confused" | "celebrating" | "asleep") changes
// the eyes and adds small extras (pickaxe, "?", "z z z", sparkles). Motion is done in styles.css.

function Eyes({ mood }) {
  if (mood === "asleep" || mood === "cheering" || mood === "celebrating") {
    // closed eyes: a sleepy "u" when asleep, a happy "^" when cheering
    const d = mood === "asleep" ? "M31.5 26.5 q2.5 2.6 5 0" : "M31.5 27.5 q2.5 -3.4 5 0";
    return <path d={d} fill="none" stroke="#1d1b18" strokeWidth="1.7" strokeLinecap="round" />;
  }
  return (
    <g className={mood === "confused" ? "eye-confused" : "eye-open"}>
      <circle cx="34" cy="26" r="3" fill="#fff" />
      <circle cx="34.8" cy="26.3" r="1.5" fill="#1d1b18" />
    </g>
  );
}

export default function Mole({ mood = "idle" }) {
  return (
    <svg className={`mole ${mood}`} viewBox="0 0 64 64" width="56" height="56" aria-hidden="true" focusable="false">
      <ellipse cx="32" cy="60" rx="16" ry="3" fill="rgba(0,0,0,0.15)" />
      <g className="mole-body">
        <ellipse cx="32" cy="44" rx="16" ry="15" fill="#7a5a43" />
        <ellipse cx="33" cy="47" rx="9" ry="9" fill="#a98467" />
        <ellipse className="paw paw-back" cx="22" cy="46" rx="4.5" ry="3.2" fill="#e88aa0" />
        <ellipse cx="30" cy="30" rx="15" ry="13" fill="#7a5a43" />
        <ellipse cx="40" cy="33" rx="7.5" ry="5.6" fill="#9c7a5e" />
        <circle cx="46" cy="32" r="2.7" fill="#e88aa0" />
        <Eyes mood={mood} />
        {/* helmet with lamp */}
        <path d="M15 25 A15 14 0 0 1 45 25 Z" fill="#f2b705" />
        <rect x="13" y="23" width="34" height="4" rx="2" fill="#d99a00" />
        <path className="beam" d="M46 17 L62 10 L62 26 Z" fill="#fff3a8" opacity="0.55" />
        <circle cx="45" cy="17" r="3.4" fill="#fffbe0" stroke="#d99a00" strokeWidth="1" />
        <g className="paw paw-front">
          <ellipse cx="37" cy="48" rx="4.5" ry="3.2" fill="#e88aa0" />
          {mood === "digging" && (
            <g className="pick">
              <line x1="37" y1="48" x2="52" y2="38" stroke="#8a6a3a" strokeWidth="2.4" strokeLinecap="round" />
              <path d="M47 33 L56 36 L53 44" fill="none" stroke="#9aa3ad" strokeWidth="2.6" strokeLinecap="round" strokeLinejoin="round" />
            </g>
          )}
        </g>
      </g>
      {mood === "digging" && (
        <g className="dirt" fill="#5b4636">
          <circle cx="54" cy="52" r="1.6" /><circle cx="58" cy="48" r="1.2" /><circle cx="50" cy="55" r="1.3" />
        </g>
      )}
      {mood === "confused" && <text className="mood-mark" x="44" y="12" fontSize="14" fontWeight="700" fill="#c2410c">?</text>}
      {mood === "asleep" && (
        <g className="zzz" fill="#6f6a61" fontWeight="700">
          <text className="z1" x="44" y="16" fontSize="9">z</text>
          <text className="z2" x="50" y="10" fontSize="7">z</text>
          <text className="z3" x="55" y="5" fontSize="5">z</text>
        </g>
      )}
      {(mood === "cheering" || mood === "celebrating") && (
        <g className="sparks" fill="#f2b705">
          <path className="s1" d="M8 12 l1.6 3.4 3.4 1.6 -3.4 1.6 -1.6 3.4 -1.6 -3.4 -3.4 -1.6 3.4 -1.6z" />
          <path className="s2" d="M54 6 l1.2 2.6 2.6 1.2 -2.6 1.2 -1.2 2.6 -1.2 -2.6 -2.6 -1.2 2.6 -1.2z" />
          {mood === "celebrating" && (
            <>
              <circle className="s3" cx="14" cy="4" r="1.8" fill="#1f7a46" />
              <circle className="s4" cx="60" cy="22" r="1.8" fill="#7a55b5" />
            </>
          )}
        </g>
      )}
    </svg>
  );
}
