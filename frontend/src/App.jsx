// App.jsx - the frame of the app (header, page, footer) and simple routing.
// Owner: Member 1 - Muhammad Muthar
//
// "Routing" = which page to show.  We keep it in the part of the address after #,
// e.g.  #/search?q=git&page=2   or   #/add   or   #/about
// so the Back button and shared links work, without an extra library.
// Also here: the page cross-fade (View Transitions API), the cursor-pet switch,
// the index icon in the header and the button ripples.

import { useEffect, useRef, useState } from "react";
import { flushSync } from "react-dom";
import SearchPage from "./pages/SearchPage.jsx";
import AddPage from "./pages/AddPage.jsx";
import AboutPage from "./pages/AboutPage.jsx";
import CursorPet from "./components/CursorPet.jsx";
import MoleHead from "./components/MoleHead.jsx";
import { prefersReducedMotion } from "./lib/motion.js";
import { startRipples } from "./lib/ripple.js";

const PET_KEY = "stackmole-pet";
const OLD_PET_KEY = "quarry-pet";   // pre-rename key, read as a fallback only
const tabOf = (path) => (path.startsWith("/add") ? "add" : path.startsWith("/about") ? "about" : "search");

function loadPetChoice() {
  try {
    // the key was renamed from "quarry-pet": read the old one once so the setting carries over
    const v = localStorage.getItem(PET_KEY) ?? localStorage.getItem(OLD_PET_KEY);
    return v === "on";
  } catch { return false; }   // off by default
}

function readRoute() {
  const hash = window.location.hash.slice(1) || "/";
  const [path, queryString = ""] = hash.split("?");
  return { path, params: new URLSearchParams(queryString) };
}

export function navigate(path, params) {
  const query = params ? `?${new URLSearchParams(params)}` : "";
  window.location.hash = `${path}${query}`;
}

export default function App() {
  const [route, setRoute] = useState(readRoute());
  const [petOn, setPetOn] = useState(loadPetChoice);
  const indexIcon = useRef(null);
  const tabRef = useRef(tabOf(route.path));

  useEffect(() => {
    const onChange = () => {
      const next = readRoute();
      const tabChanged = tabOf(next.path) !== tabRef.current;
      tabRef.current = tabOf(next.path);
      // Between the three pages: cross-fade with the View Transitions API when the browser
      // has it (and motion is allowed); otherwise just switch at once.
      if (tabChanged && document.startViewTransition && !prefersReducedMotion()) {
        const root = document.documentElement;
        root.classList.add("vt-active");          // only now does <main> get its transition name (see styles.css)
        const transition = document.startViewTransition(() => flushSync(() => setRoute(next)));
        transition.finished.finally(() => root.classList.remove("vt-active"));
      } else {
        setRoute(next);
      }
    };
    window.addEventListener("hashchange", onChange);
    return () => window.removeEventListener("hashchange", onChange);
  }, []);

  useEffect(() => startRipples(), []);

  // the header index icon pulses once when the "document added" card has flown into it
  useEffect(() => {
    const pulse = () => {
      const icon = indexIcon.current;
      if (!icon) return;
      icon.classList.remove("pulse");
      void icon.getBoundingClientRect();        // restart the animation if it is already running
      icon.classList.add("pulse");
    };
    window.addEventListener("stackmole-indexed", pulse);
    return () => window.removeEventListener("stackmole-indexed", pulse);
  }, []);

  function togglePet() {
    const next = !petOn;
    setPetOn(next);
    try { localStorage.setItem(PET_KEY, next ? "on" : "off"); } catch { /* private mode: just not remembered */ }
  }

  const tab = tabOf(route.path);

  return (
    <div className="app">
      <nav className="nav">
        <a href="#/" className="nav-brand">
          <span className="logo-mark"><MoleHead /></span> StackMole
        </a>
        <div className="nav-links">
          <a href="#/" className={tab === "search" ? "active" : ""}>Search</a>
          <a href="#/add" className={tab === "add" ? "active" : ""}>Add documents</a>
          <a href="#/about" className={tab === "about" ? "active" : ""}>How it works</a>
          <button className={`pet-toggle ${petOn ? "on" : ""}`} onClick={togglePet} aria-pressed={petOn}
                  aria-label="Cursor pet" title={petOn ? "Turn the cursor pet off" : "Turn the cursor pet on"}>
            <svg viewBox="0 0 24 24" aria-hidden="true">
              <ellipse cx="12" cy="16" rx="5" ry="4" fill="currentColor" />
              <ellipse cx="5" cy="10" rx="2" ry="2.6" fill="currentColor" />
              <ellipse cx="9.3" cy="5.5" rx="2" ry="2.6" fill="currentColor" />
              <ellipse cx="14.7" cy="5.5" rx="2" ry="2.6" fill="currentColor" />
              <ellipse cx="19" cy="10" rx="2" ry="2.6" fill="currentColor" />
            </svg>
          </button>
          <span id="index-icon" ref={indexIcon} className="index-icon" aria-hidden="true">
            <svg viewBox="0 0 24 24"><path d="M12 3 3 8l9 5 9-5-9-5zM3 12l9 5 9-5M3 16l9 5 9-5" fill="none" stroke="currentColor" strokeWidth="1.8" strokeLinejoin="round" /></svg>
          </span>
        </div>
      </nav>

      <main className="main">
        {tab === "search" && <SearchPage params={route.params} />}
        {tab === "add" && <AddPage />}
        {tab === "about" && <AboutPage />}
      </main>

      <footer className="footer">
        Content from{" "}
        <a href="https://softwareengineering.stackexchange.com" target="_blank" rel="noreferrer">
          Software Engineering Stack Exchange
        </a>
        , licensed under{" "}
        <a href="https://creativecommons.org/licenses/by-sa/4.0/" target="_blank" rel="noreferrer">
          CC BY-SA
        </a>{" "}
        (version shown on each result). CS-250 Data Structures &amp; Algorithms project, NUST SEECS.
      </footer>
      <CursorPet enabled={petOn} />
    </div>
  );
}
