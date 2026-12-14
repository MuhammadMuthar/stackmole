// EmptyHole.jsx - friendly "nothing found" picture: a mole peeks out of an empty hole
// and looks left and right. Purely decorative (aria-hidden); the text next to it says it all.

export default function EmptyHole() {
  return (
    <svg className="empty-hole" viewBox="0 0 160 110" aria-hidden="true">
      <ellipse cx="80" cy="96" rx="62" ry="12" fill="#5b4636" />
      <ellipse cx="80" cy="93" rx="50" ry="8" fill="#2c211a" />
      <clipPath id="hole-clip"><rect x="0" y="0" width="160" height="95" /></clipPath>
      <g clipPath="url(#hole-clip)">
      <g className="hole-mole">
        <path d="M52 94 C52 52 108 52 108 94 Z" fill="#7a5a43" />
        <path d="M60 62 A20 17 0 0 1 100 62 Z" fill="#f2b705" />
        <rect x="56" y="60" width="48" height="5" rx="2.5" fill="#d99a00" />
        <circle cx="80" cy="53" r="4" fill="#fff6c9" />
        <g className="hole-eyes">
          <circle cx="68" cy="76" r="5" fill="#fff" />
          <circle cx="92" cy="76" r="5" fill="#fff" />
          <circle className="pupil" cx="68" cy="76" r="2.4" fill="#1d1b18" />
          <circle className="pupil" cx="92" cy="76" r="2.4" fill="#1d1b18" />
        </g>
        <ellipse cx="80" cy="85" rx="6" ry="4.5" fill="#e88aa0" />
      </g>
      </g>
      <text className="hole-q q1" x="118" y="38" fontSize="16" fill="#c2410c">?</text>
      <text className="hole-q q2" x="34" y="32" fontSize="12" fill="#c2410c">?</text>
    </svg>
  );
}
