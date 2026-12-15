// Celebration.jsx - what happens after documents are added: a checkmark that draws itself,
// a short confetti burst (40 small divs, removed after 1.2 s) and a card
// "Indexed in X ms · N new words" that shrinks and flies to the index icon in the header.
// With "reduce motion" on: just the checkmark and the card, still, for a few seconds.

import { useEffect, useMemo, useRef, useState } from "react";
import { emitIndexed, prefersReducedMotion } from "../lib/motion.js";

const COLOURS = ["#c2410c", "#f2b705", "#1f7a46", "#1f4fbf", "#7a55b5", "#e88aa0"];
const PARTICLES = 40;
const CONFETTI_MS = 1200;
const CARD_HOLD_MS = 1600;       // how long the card stays before it flies away
const FLY_MS = 500;
const STILL_MS = 4000;           // how long the still card stays with reduced motion

function makeParticles() {
  return Array.from({ length: PARTICLES }, (_, i) => {
    const angle = Math.random() * Math.PI * 2;
    const distance = 70 + Math.random() * 130;
    return {
      "--dx": `${Math.cos(angle) * distance}px`,
      "--dy": `${Math.sin(angle) * distance - 40}px`,
      "--rot": `${Math.random() * 720 - 360}deg`,
      "--c": COLOURS[i % COLOURS.length],
      "--d": `${Math.random() * 120}ms`,
    };
  });
}

export default function Celebration({ summary, onDone }) {
  const calm = prefersReducedMotion();
  const [confetti, setConfetti] = useState(!calm);
  const particles = useMemo(makeParticles, []);
  const cardRef = useRef(null);

  useEffect(() => {
    const timers = [];
    let flight = null;
    if (calm) {
      timers.push(setTimeout(onDone, STILL_MS));
    } else {
      timers.push(setTimeout(() => setConfetti(false), CONFETTI_MS));     // remove the particles from the DOM
      timers.push(setTimeout(() => {
        const target = document.getElementById("index-icon");
        const card = cardRef.current;
        if (!target || !card) return onDone();
        const from = card.getBoundingClientRect();
        const to = target.getBoundingClientRect();
        const dx = to.left + to.width / 2 - (from.left + from.width / 2);
        const dy = to.top + to.height / 2 - (from.top + from.height / 2);
        flight = card.animate(
          [{ transform: "none", opacity: 1 }, { transform: `translate(${dx}px, ${dy}px) scale(0.08)`, opacity: 0.4 }],
          { duration: FLY_MS, easing: "cubic-bezier(0.5, 0, 0.75, 0)", fill: "forwards" });
        flight.onfinish = () => { emitIndexed(); onDone(); };
      }, CARD_HOLD_MS));
    }
    return () => { timers.forEach(clearTimeout); flight?.cancel(); };
  }, [calm, onDone]);

  const { count, took_ms, new_words } = summary;
  return (
    <div className="celebrate" role="status">
      <div className="check-wrap">
        <svg className="check" viewBox="0 0 52 52" aria-hidden="true">
          <circle className="check-circle" cx="26" cy="26" r="23" pathLength="1" />
          <path className="check-tick" d="M15 27 l8 8 l14 -16" pathLength="1" />
        </svg>
        {confetti && (
          <div className="confetti" aria-hidden="true">
            {particles.map((style, i) => <i key={i} style={style} />)}
          </div>
        )}
      </div>
      <div className="index-card" ref={cardRef}>
        <b>{count === 1 ? "Document added" : `${count} documents added`}</b>
        <span>Indexed in {took_ms} ms · {new_words} new words</span>
      </div>
    </div>
  );
}
