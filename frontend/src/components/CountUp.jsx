// CountUp.jsx - a number that counts up from 0 to its value in about 400 ms (ease-out).
// The real value is in the page at once for screen readers; only the digits animate.

import { useEffect, useState } from "react";
import { prefersReducedMotion } from "../lib/motion.js";

export default function CountUp({ value, decimals = 0, duration = 400 }) {
  const [shown, setShown] = useState(value);

  useEffect(() => {
    if (prefersReducedMotion()) {
      setShown(value);
      return;
    }
    let frame;
    const start = performance.now();
    const tick = (now) => {
      const t = Math.min(1, (now - start) / duration);
      setShown(value * (1 - Math.pow(1 - t, 3)));      // ease-out cubic
      if (t < 1) frame = requestAnimationFrame(tick);   // stops by itself when finished
    };
    frame = requestAnimationFrame(tick);
    return () => cancelAnimationFrame(frame);
  }, [value, duration]);

  const text = decimals ? shown.toFixed(decimals) : Math.round(shown).toLocaleString();
  return <span className="count-up">{text}</span>;
}
