// motion.js - tiny helpers shared by all animations: "is motion allowed?" and the little
// event channels the pet, the header icon and the pages use to talk to each other.

const REDUCED = "(prefers-reduced-motion: reduce)";

// True when the visitor asked their system for less motion. Every JS animation checks this.
export function prefersReducedMotion() {
  return typeof window !== "undefined" && window.matchMedia(REDUCED).matches;
}

// Calls `listener(isReduced)` whenever the system setting changes; returns the "stop" function.
export function watchReducedMotion(listener) {
  const query = window.matchMedia(REDUCED);
  const onChange = () => listener(query.matches);
  query.addEventListener("change", onChange);
  return () => query.removeEventListener("change", onChange);
}

// ---- mood channel: pages tell the cursor pet what is going on --------------------
// mood is one of: "digging" | "cheering" | "confused" | "celebrating" | "idle"
export function emitMood(mood) {
  window.dispatchEvent(new CustomEvent("stackmole-mood", { detail: mood }));
}

// ---- header index icon: the "added document" card flies there, then it pulses -----
export function emitIndexed() {
  window.dispatchEvent(new Event("stackmole-indexed"));
}
