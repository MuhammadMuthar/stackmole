// MoleHead.jsx - just the head of our mole (helmet, lamp, eye, nose), small enough for the logo.
// Same shapes and colours as Mole.jsx, cropped with the viewBox.

export default function MoleHead() {
  return (
    <svg className="mole-head" viewBox="13 14 36 30" width="22" height="22" aria-hidden="true" focusable="false">
      <ellipse cx="30" cy="30" rx="15" ry="13" fill="#7a5a43" />
      <ellipse cx="40" cy="33" rx="7.5" ry="5.6" fill="#9c7a5e" />
      <circle cx="46" cy="32" r="2.7" fill="#e88aa0" />
      <circle cx="34" cy="26" r="3" fill="#fff" />
      <circle cx="34.8" cy="26.3" r="1.5" fill="#1d1b18" />
      <path d="M15 25 A15 14 0 0 1 45 25 Z" fill="#f2b705" />
      <rect x="13" y="23" width="34" height="4" rx="2" fill="#d99a00" />
      <circle cx="45" cy="17" r="3.4" fill="#fffbe0" stroke="#d99a00" strokeWidth="1" />
    </svg>
  );
}
