// SPDX-License-Identifier: GPL-3.0-only
// JIANT Studio's engine picker relay (V10.9.66): a Cloudflare Worker between the Studio page (a static site, no secrets)
// and GitHub Actions. It starts a build of JIANT FM without the engines a user left out (engine-build.yml), tells its
// state, and hands the finished package to the browser with CORS (GitHub's release files have none).
//   POST /build   {"off": ["WHEEL", "ANIMAL"]}  -> {"key", "status": "ready" | "building" | "busy", "url"?}
//   GET  /status/<key>                          -> {"key", "status": "ready" | "building" | "failed" | "unknown", "url"?}
//   GET  /fw/<key>                              -> the .fwsc package
//   GET  /sizes                                 -> every engine's flash (the newest eng-sizes* release's engine-sizes.json)
//   GET  /check                                 -> what the token can reach (the base, the runs), for setting it up
// Secrets / vars (wrangler.toml, `wrangler secret put GH_TOKEN`): GH_TOKEN (a fine-grained token: this repository,
// Actions read and write, Contents read), REPO ("juanjiant-bit/JIANT"), ORIGINS (the Studio's origins, comma separated).
const ENGINES = ["ANALOG", "DRUM", "PHASE", "LOFI", "FORMANT", "WHEEL", "STRING", "WAVE", "WEST", "FM6", "MUTANT", "ANIMAL", "INPUT"];
const EXTRAS = ["DRUMR", "ELEC"];   // (V10.9.68) engines a build can put in: DRUM-R (in DRUM-X), ELÉCTRICA (in STRING)
const MAX_RUNNING = 3;

function cors(env, req) {
  const o = req.headers.get("Origin") || "";
  const ok = (env.ORIGINS || "").split(",").map(s => s.trim()).filter(Boolean);
  return {
    "Access-Control-Allow-Origin": ok.includes(o) ? o : ok[0] || "*",
    "Access-Control-Allow-Methods": "GET, POST, OPTIONS",
    "Access-Control-Allow-Headers": "Content-Type",
    "Vary": "Origin",
  };
}
const json = (env, req, body, status = 200) =>
  new Response(JSON.stringify(body), { status, headers: { "Content-Type": "application/json", ...cors(env, req) } });

async function gh(env, path, init = {}) {
  const r = await fetch(`https://api.github.com/repos/${env.REPO}${path}`, {
    ...init,
    headers: { "Authorization": `Bearer ${env.GH_TOKEN}`, "Accept": "application/vnd.github+json",
               "User-Agent": "jiant-studio-worker", "X-GitHub-Api-Version": "2022-11-28", ...(init.headers || {}) },
  });
  return r;
}
// a release file: GitHub answers with a redirect to its storage, fetched there without the token
async function asset(env, id) {
  const r = await gh(env, `/releases/assets/${id}`, { headers: { "Accept": "application/octet-stream" }, redirect: "manual" });
  const loc = r.headers.get("Location");
  return loc ? fetch(loc) : r;
}
async function sha256hex(s) {
  const d = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(s));
  return [...new Uint8Array(d)].map(b => b.toString(16).padStart(2, "0")).join("");
}
// the beta the Studio installs (web/PREVIEW on main): the base every custom build starts from
async function baseCommit(env) {
  const r = await gh(env, "/contents/web/PREVIEW?ref=main", { headers: { "Accept": "application/vnd.github.raw" } });
  if (!r.ok) throw new Error("no base");
  const s = (await r.text()).trim();
  if (!/^[0-9a-f]{40}$/.test(s)) throw new Error("bad base");
  return s;
}
async function release(env, key) {
  const r = await gh(env, `/releases/tags/eng-${key}`);
  return r.ok ? r.json() : null;
}
async function runs(env) {
  const r = await gh(env, "/actions/workflows/engine-build.yml/runs?per_page=30");
  return r.ok ? (await r.json()).workflow_runs || [] : [];
}
const runOf = (all, key) => all.find(w => (w.name || w.display_title || "").includes(key) || (w.display_title || "").includes(key));

export default {
  async fetch(req, env) {
    const url = new URL(req.url);
    if (req.method === "OPTIONS") return new Response(null, { headers: cors(env, req) });
    try {
      if (req.method === "POST" && url.pathname === "/build") {
        const body = await req.json().catch(() => ({}));
        const off = [...new Set((body.off || []).map(x => String(x).toUpperCase()))].filter(x => ENGINES.includes(x)).sort();
        const on = [...new Set((body.on || []).map(x => String(x).toUpperCase()))].filter(x => EXTRAS.includes(x)).sort();
        const base = await baseCommit(env);
        const key = (await sha256hex(base + ":" + off.join(",") + (on.length ? "+" + on.join(",") : ""))).slice(0, 12);
        const rel = await release(env, key);
        if (rel) return json(env, req, { key, on, status: "ready", url: `${url.origin}/fw/${key}` });
        const all = await runs(env);
        const mine = runOf(all, key);
        if (mine && mine.status !== "completed") return json(env, req, { key, on, status: "building" });
        if (all.filter(w => w.status !== "completed").length >= MAX_RUNNING) return json(env, req, { key, on, status: "busy" }, 429);
        const d = await gh(env, "/actions/workflows/engine-build.yml/dispatches", {
          method: "POST", body: JSON.stringify({ ref: "main", inputs: { engines: off.join(","), key, ref: base, extras: on.join(",") } }) });
        if (!d.ok) return json(env, req, { key, on, status: "failed", error: `dispatch ${d.status}` }, 502);
        return json(env, req, { key, on, status: "building" });   // (`on`: the engines added, so the Studio knows this relay adds them)
      }
      if (req.method === "GET" && url.pathname.startsWith("/status/")) {
        const key = url.pathname.slice(8).replace(/[^0-9a-f]/g, "").slice(0, 12);
        if (await release(env, key)) return json(env, req, { key, status: "ready", url: `${url.origin}/fw/${key}` });
        const mine = runOf(await runs(env), key);
        if (!mine) return json(env, req, { key, status: "unknown" });
        return json(env, req, { key, status: mine.status !== "completed" ? "building" : mine.conclusion === "success" ? "ready" : "failed" });
      }
      if (req.method === "GET" && url.pathname.startsWith("/fw/")) {
        const key = url.pathname.slice(4).replace(/[^0-9a-f]/g, "").slice(0, 12);
        const rel = await release(env, key);
        const a = rel && (rel.assets || []).find(x => x.name.endsWith(".fwsc"));
        if (!a) return json(env, req, { key, status: "unknown" }, 404);
        const r = await asset(env, a.id);
        return new Response(r.body, { status: r.status, headers: { "Content-Type": "application/octet-stream",
          "Content-Disposition": `attachment; filename="${a.name}"`, ...cors(env, req) } });
      }
      if (req.method === "GET" && url.pathname === "/check") {
        const c = await gh(env, "/contents/web/PREVIEW?ref=main", { headers: { "Accept": "application/vnd.github.raw" } });
        const w = await gh(env, "/actions/workflows/engine-build.yml");
        const rr = await gh(env, "/actions/workflows/engine-build.yml/runs?per_page=1");
        return json(env, req, { repo: env.REPO, token: !!env.GH_TOKEN, base: c.status, workflow: w.status, runs: rr.status,
                                origins: env.ORIGINS || "" });
      }
      if (req.method === "GET" && url.pathname === "/sizes") {
        const r = await gh(env, "/releases?per_page=50");
        const rel = r.ok ? (await r.json()).find(x => x.tag_name.startsWith("eng-sizes")) : null;
        const a = rel && (rel.assets || []).find(x => x.name === "engine-sizes.json");
        if (!a) return json(env, req, { error: "no sizes yet" }, 404);
        const f = await asset(env, a.id);
        return new Response(await f.text(), { headers: { "Content-Type": "application/json", "Cache-Control": "max-age=300", ...cors(env, req) } });
      }
      return json(env, req, { error: "not found" }, 404);
    } catch (e) {
      return json(env, req, { error: String(e && e.message || e) }, 500);
    }
  },
};
