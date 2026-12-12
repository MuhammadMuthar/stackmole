// ripple.js - the click ripple on buttons. One listener on the whole page ("event
// delegation"), so no button needs any extra code. Only used when motion is allowed.

import { prefersReducedMotion } from "./motion.js";

const RIPPLE_BUTTONS = ".primary, .search-button, .example, .pagination button, .tag, .pet-toggle";

export function startRipples() {
  function onPointerDown(event) {
    const button = event.target.closest?.(RIPPLE_BUTTONS);
    if (!button || button.disabled || prefersReducedMotion()) return;
    const box = button.getBoundingClientRect();
    const size = Math.max(box.width, box.height) * 2;
    const ripple = document.createElement("span");
    ripple.className = "ripple";
    ripple.setAttribute("aria-hidden", "true");
    ripple.style.cssText =
      `width:${size}px;height:${size}px;left:${event.clientX - box.left - size / 2}px;top:${event.clientY - box.top - size / 2}px`;
    button.appendChild(ripple);
    setTimeout(() => ripple.remove(), 600);
  }
  document.addEventListener("pointerdown", onPointerDown);
  return () => document.removeEventListener("pointerdown", onPointerDown);
}
