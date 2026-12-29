// SPDX-License-Identifier: GPL-3.0-only
// JIANT Studio's engine picker relay (V10.9.66): a Cloudflare Worker between the Studio page (a static site, no secrets)
// and GitHub Actions. It starts a build of JIANT FM without the engines a user left out (engine-build.yml), tells its
// state, and hands the finished package to the browser with CORS (GitHub's release files have none).
//   POST /build   {"off": ["WHEEL", "ANIMAL"], "on": ["DRUMR"], "board": "fm1"}  -> {"key", "status": "ready" | "building" | "busy", "url"?}
//                 (V10.9.71) board: fm1 (the default), or the SMK-37's smk37-pro, smk37-elite, smk37-pro-save,
//                 smk37-elite-save (-save: the build that stores), built from web/SMK_BASE on main
//   GET  /status/<key>                          -> {"key", "status": "ready" | "building" | "failed" | "unknown", "url"?}
//   GET  /fw/<key>                              -> the .fwsc package
//   GET  /sizes[?board=smk37-pro]               -> every engine's flash (the newest eng-sizes* release's engine-sizes.json;
//                                                  the SMK-37's: eng-sizes-<board>)
//   GET  /check                                 -> what the token can reach (the base, the runs), for setting it up
// Secrets / vars (wrangler.toml, `wrangler secret put GH_TOKEN`): GH_TOKEN (a fine-grained token: this repository,
// Actions read and write, Contents read), REPO ("juanjiant-bit/JIANT"), ORIGINS (the Studio's origins, comma separated).
const ENGINES = ["ANALOG", "DRUM", "PHASE", "LOFI", "FORMANT", "WHEEL", "STRING", "WAVE", "WEST", "FM6", "MUTANT", "ANIMAL", "INPUT"];
const FEATS = ["GEN"];   // (V10.9.72) parts of JIANT a build can leave out, sent among the engines off (tools/build.py)
const EXTRAS = ["DRUMR", "ELEC", "SAMPLER", "SAMPLER2", "SAMPLERW", "MUTANT", "CLAY", "PERF", "HIVE"];   // (V10.9.78: JIANT BYTE's HIVE)
const FM1_ONLY = ["HIVE"];   // (V10.9.78: not in the SMK-37's port yet)   // (V10.9.77: MUTANT, DRONE CLAY, PERFORM's audio effects out of the default)
                                                  // (V10.9.68) engines a build can put in: DRUM-R (in DRUM-X), ELÉCTRICA (in STRING);
                                                // (V10.9.73) SAMPLER (engine 4: the FM-1 only, its bank in songs 5-6's flash)
const EXTRAS_FM1 = ["SAMPLER", "SAMPLER2", "SAMPLERW"];   // (one of them: its bank in songs 5-6, 3-6, the wavetables)
const MAX_RUNNING = 3;
const BOARDS = ["fm1", "smk37-pro", "smk37-elite", "smk37-pro-save", "smk37-elite-save"];   // (V10.9.71)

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
// (V10.9.71) the SMK-37 port the Studio installs (web/SMK_BASE on main): the base of the SMK-37's custom builds
async function smkBase(env) {
  const r = await gh(env, "/contents/web/SMK_BASE?ref=main", { headers: { "Accept": "application/vnd.github.raw" } });
  if (!r.ok) throw new Error("no SMK base");
  const s = (await r.text()).trim();
  if (!/^[0-9a-f]{40}$/.test(s)) throw new Error("bad SMK base");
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
// (V10.9.74) a failed build's reason: the workflow's "::error::reason=..." annotation (engine-build.yml one()):
// TOO_BIG (over: the bytes past the slot), RAM, SEG, MISSING (an extra asked for, not built), OTHER
async function failReason(env, run) {
  try {
    const j = await gh(env, `/actions/runs/${run.id}/jobs`);
    if (!j.ok) return {};
    for (const job of (await j.json()).jobs || []) {
      const a = await gh(env, `/check-runs/${job.id}/annotations`);
      if (!a.ok) continue;
      for (const x of await a.json()) {
        const m = /reason=([A-Z_]+)(?: over=(\d+))?(?: extra=([A-Z0-9]+))?/.exec(x.message || "");
        if (m) return { reason: m[1], ...(m[2] ? { over: +m[2] } : {}), ...(m[3] ? { extra: m[3] } : {}) };
      }
    }
  } catch (_) {}
  return {};
}
const runOf = (all, key) => all.find(w => (w.name || w.display_title || "").includes(key) || (w.display_title || "").includes(key));

export default {
  async fetch(req, env) {
    const url = new URL(req.url);
    if (req.method === "OPTIONS") return new Response(null, { headers: cors(env, req) });
    try {
      if (req.method === "POST" && url.pathname === "/build") {
        const body = await req.json().catch(() => ({}));
        const off = [...new Set((body.off || []).map(x => String(x).toUpperCase()))].filter(x => ENGINES.includes(x) || FEATS.includes(x)).sort();
        const board = BOARDS.includes(String(body.board || "fm1")) ? String(body.board || "fm1") : "fm1";
        const on = [...new Set((body.on || []).map(x => String(x).toUpperCase()))]
          .filter(x => EXTRAS.includes(x) && (board === "fm1" || (!EXTRAS_FM1.includes(x) && !FM1_ONLY.includes(x))))
          .filter((x, i, a) => !EXTRAS_FM1.includes(x) || a.find(y => EXTRAS_FM1.includes(y)) === x).sort();
        const base = board === "fm1" ? await baseCommit(env) : await smkBase(env);
        const key = (await sha256hex(base + ":" + off.join(",") + (on.length ? "+" + on.join(",") : "") +
                                     (board === "fm1" ? "" : "@" + board))).slice(0, 12);
        const rel = await release(env, key);
        if (rel) return json(env, req, { key, on, board, status: "ready", url: `${url.origin}/fw/${key}` });
        const all = await runs(env);
        const mine = runOf(all, key);
        if (mine && mine.status !== "completed") return json(env, req, { key, on, board, status: "building" });
        if (all.filter(w => w.status !== "completed").length >= MAX_RUNNING) return json(env, req, { key, on, board, status: "busy" }, 429);
        const inputs = { engines: off.join(","), key, ref: base, extras: on.join(",") };
        if (board !== "fm1") inputs.board = board;
        const d = await gh(env, "/actions/workflows/engine-build.yml/dispatches", {
          method: "POST", body: JSON.stringify({ ref: "main", inputs }) });
        if (!d.ok) return json(env, req, { key, on, board, status: "failed", error: `dispatch ${d.status}` }, 502);
        return json(env, req, { key, on, board, status: "building" });   // (`on`: the engines added, so the Studio knows this relay adds them)
      }
      if (req.method === "GET" && url.pathname.startsWith("/status/")) {
        const key = url.pathname.slice(8).replace(/[^0-9a-f]/g, "").slice(0, 12);
        if (await release(env, key)) return json(env, req, { key, status: "ready", url: `${url.origin}/fw/${key}` });
        const mine = runOf(await runs(env), key);
        if (!mine) return json(env, req, { key, status: "unknown" });
        if (mine.status !== "completed") return json(env, req, { key, status: "building" });
        if (mine.conclusion === "success") return json(env, req, { key, status: "ready" });
        return json(env, req, { key, status: "failed", ...(await failReason(env, mine)) });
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
        const want = url.searchParams.get("board") || "fm1";
        const board = BOARDS.includes(want) ? want : "fm1";
        const r = await gh(env, "/releases?per_page=100");
        const rel = r.ok ? (await r.json()).find(x => board === "fm1" ? x.tag_name.startsWith("eng-sizes") && !x.tag_name.includes("smk37")
                                                                     : x.tag_name === `eng-sizes-${board.replace("elite", "pro")}`) : null;   // (the Elite: the Pro's, the same code)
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
