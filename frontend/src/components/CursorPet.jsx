// CursorPet.jsx - the mole that follows the mouse (off by default, switched in the header).
// - Follows with a smooth delay: every animation frame it moves 12 % of the way to a spot
//   next to the pointer (never ON it), faces the way it walks and bounces while moving.
// - Moods come from the app through "stackmole-mood" events (see lib/motion.js);
//   after 30 s without mouse movement it falls asleep.
// - The requestAnimationFrame loop only runs while the pet is catching up with the mouse,
//   and not at all when the pet is off, on small screens or with "reduce motion".

import { useEffect, useRef, useState } from "react";
import Mole from "./Mole.jsx";
import { prefersReducedMotion, watchReducedMotion } from "../lib/motion.js";

const MIN_WIDTH = 700;          // hidden on narrower screens
const SLEEP_AFTER_MS = 30000;
const MOOD_HOLD_MS = 3500;      // "cheering" etc. go back to idle after this long
const FOLLOW = 0.12;            // share of the distance covered per frame (smaller = lazier)
const SIZE = 56;
const GAP = 34;                 // distance kept from the pointer

function petAllowed() {
  return window.innerWidth >= MIN_WIDTH && !prefersReducedMotion();
}

export default function CursorPet({ enabled }) {
  const [allowed, setAllowed] = useState(petAllowed);
  const [mood, setMood] = useState("idle");
  const [asleep, setAsleep] = useState(false);
  const petRef = useRef(null);
  const flipRef = useRef(null);

  useEffect(() => {
    const update = () => setAllowed(petAllowed());
    window.addEventListener("resize", update);
    const stopWatching = watchReducedMotion(update);
    return () => { window.removeEventListener("resize", update); stopWatching(); };
  }, []);

  const active = enabled && allowed;

  useEffect(() => {
    if (!active) return;
    const pet = petRef.current;
    const flip = flipRef.current;
    const pos = { x: 0, y: 0 };
    const target = { x: 0, y: 0 };
    let facing = 1;
    let frame = 0;
    let seenMouse = false;
    let sleepTimer;
    let moodTimer;

    function step() {
      const dx = target.x - pos.x;
      const dy = target.y - pos.y;
      pos.x += dx * FOLLOW;
      pos.y += dy * FOLLOW;
      if (Math.abs(dx) > 3) facing = dx > 0 ? 1 : -1;
      const moving = Math.hypot(dx, dy) > 3;
      pet.style.transform = `translate3d(${pos.x}px, ${pos.y}px, 0)`;
      flip.style.transform = `scaleX(${facing})`;
      pet.classList.toggle("walking", moving);
      frame = moving ? requestAnimationFrame(step) : 0;     // settled: stop until the mouse moves again
    }

    function onMouseMove(event) {
      // sit beside the pointer; flip to its other side near the screen edges
      const nearRight = event.clientX > window.innerWidth - SIZE - GAP;
      const nearBottom = event.clientY > window.innerHeight - SIZE - GAP;
      target.x = event.clientX + (nearRight ? -GAP - SIZE : GAP);
      target.y = event.clientY + (nearBottom ? -GAP - SIZE : GAP);
      if (!seenMouse) {                                      // first move: appear in place
        seenMouse = true;
        pos.x = target.x;
        pos.y = target.y;
        pet.style.visibility = "visible";
      }
      setAsleep(false);
      clearTimeout(sleepTimer);
      sleepTimer = setTimeout(() => setAsleep(true), SLEEP_AFTER_MS);
      if (!frame) frame = requestAnimationFrame(step);
    }

    function onMood(event) {
      clearTimeout(moodTimer);
      setMood(event.detail);
      if (event.detail !== "digging" && event.detail !== "idle") {
        moodTimer = setTimeout(() => setMood("idle"), MOOD_HOLD_MS);
      }
    }

    sleepTimer = setTimeout(() => setAsleep(true), SLEEP_AFTER_MS);
    window.addEventListener("mousemove", onMouseMove, { passive: true });
    window.addEventListener("stackmole-mood", onMood);
    return () => {
      cancelAnimationFrame(frame);
      clearTimeout(sleepTimer);
      clearTimeout(moodTimer);
      window.removeEventListener("mousemove", onMouseMove);
      window.removeEventListener("stackmole-mood", onMood);
    };
  }, [active]);

  if (!active) return null;
  return (
    <div className="pet" ref={petRef} aria-hidden="true">
      <div className="pet-flip" ref={flipRef}>
        <div className="pet-bounce"><Mole mood={asleep ? "asleep" : mood} /></div>
      </div>
    </div>
  );
}
