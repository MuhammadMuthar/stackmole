// api.js - every call from the browser to our Python API lives here.
// Owner: Member 1 - Muhammad Muthar

async function request(path, options = {}) {
  const response = await fetch(path, options);
  const data = await response.json().catch(() => ({}));
  if (!response.ok) {
    // FastAPI puts error messages in "detail"
    const detail = typeof data.detail === "string" ? data.detail : "Something went wrong";
    throw new Error(detail);
  }
  return data;
}

export function search(query, page, semantic) {
  const params = new URLSearchParams({ q: query, page, size: 10, semantic });
  return request(`/api/search?${params}`);
}

export function autocomplete(text, signal) {
  return request(`/api/autocomplete?${new URLSearchParams({ q: text })}`, { signal });
}

export function getDocument(docId) {
  return request(`/api/documents/${docId}`);
}

export function addDocument(doc) {
  return request("/api/documents", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(doc),
  });
}

export function uploadFile(file) {
  const form = new FormData();
  form.append("file", file);
  return request("/api/documents/upload", { method: "POST", body: form });
}

export function getStats() {
  return request("/api/stats");
}

export function mergeNow() {
  return request("/api/merge", { method: "POST" });
}

// Word IDs, barrels and posting-list lengths of a query (for the "How it works" animation).
export function explain(query) {
  return request(`/api/explain?${new URLSearchParams({ q: query })}`);
}
