"use strict";
const $ = (id) => document.getElementById(id);
const icon = (name) => "assets/icons/" + name + ".svg";
const art = (name) => "assets/art/" + name;
const svgNS = "http://www.w3.org/2000/svg";
function html(tag, cls, value) {
  const el = document.createElement(tag);
  if (cls) el.className = cls;
  if (value !== undefined) el.textContent = value;
  return el;
}
function svg(tag, attrs) {
  const el = document.createElementNS(svgNS, tag);
  for (const [k, v] of Object.entries(attrs)) el.setAttribute(k, v);
  return el;
}
function put(id, value) {
  if ($(id).textContent !== value) $(id).textContent = value;
}
const goals = [
  "Waiting for friends…",
  "Stop the endless comebacks.",
  "Guess who comes back.",
  "Send one signal. Save everyone.",
  "Help the vault open.",
  "Swap drivers. Keep readings coming.",
  "Keep the alarm moving.",
  "Give just enough access.",
  "Keep sneaky code out.",
];
const wins = [
  "",
  "The caretaker let its friend stay stopped.",
  "Exactly the friends you picked came back.",
  "One signal got a reply. Everyone made it.",
  "The sender gave the vault a boost.",
  "The new driver took over. Every reading arrived.",
  "Little pings let the alarm keep moving.",
  "Hardware unlocked. The master key stayed locked.",
  "The good program ran. The planted one stayed out.",
];
function plain(f, u) {
  if (!u.pid) return "Down";
  const answer = (f.extra || "")
    .split("\n")
    .find((l) => l.trim().startsWith(u.name + "'s answer:"));
  if (answer && !answer.includes("(still waiting)")) return "Answered";
  if (["REPLY", "SEND"].includes(u.state)) return "Waiting";
  if (u.state === "RECEIVE") return "Idle";
  if (["RUNNING", "READY"].includes(u.state)) return "Running";
  if (["SIGWAITINFO", "SIGSUSPEND"].includes(u.state)) return "Paused";
  if (f.units.some((v) => v.pid && v.blocked === u.name)) return "Busy";
  if (u.state === "NANOSLEEP") return "Sleeping";
  return "Unknown";
}
// What the player did to a friend, read from the frame: Gridlock counts the SIGUSR1s each unit got
// ("signals used: 1 of 1 (planner x1)"), and a lost check names its casualty. The frame says a
// casualty died, not which signal killed it, so that sticker says "killed".
function deeds(f) {
  const out = {};
  const sig = (f.extra || "").match(/signals used:[^(\n]*\(([^)]*)\)/);
  if (sig) for (const m of sig[1].matchAll(/(\w+) x(\d+)/g)) out[m[1]] = { kind: "signal", text: "SIGUSR1" };
  const hit = f.result === "LOST" && (f.check || "").match(/casualty: (\w+)/);
  if (hit && !f.units.find((u) => u.name === hit[1])?.pid) out[hit[1]] = { kind: "killed", text: "killed" };
  return out;
}
function explanation(f) {
  if (!f.level || !f.units?.length) return "Start a puzzle in the console.";
  const extra = f.extra || "",
    check = f.check || "";
  const unit = (name) => f.units.find((u) => u.name === name);
  if (f.result === "WON") return wins[f.level] || "The puzzle is solved.";
  if (f.result === "LOST") {
    if (f.level === 3 && /casualty:/.test(check))
      return "One friend went down.";
    if (f.level === 3) return "The signal was spent. Nobody got free.";
    if (f.level === 2 && /prediction.*does not match/.test(check))
      return "Different friends came back than you guessed.";
    if (f.level === 2 && /prediction/i.test(check))
      return "The restarts missed your prediction.";
    if (f.level === 1 && !unit("slm")?.pid) return "The caretaker went down.";
    if (f.level === 5 && /failed/i.test(check))
      return "The display missed a reading.";
    if (f.units.some((u) => !u.pid)) return "A friend went down.";
    return "That move broke the puzzle.";
  }
  switch (f.level) {
    case 1:
      if (unit("beacon")?.gen > 1 && unit("beacon").pid)
        return "The caretaker brought its friend back again.";
      return unit("beacon")?.pid
        ? "The caretaker keeps watch."
        : "One friend stopped. The caretaker is still here.";
    case 2:
      if (/prediction:\s+\(none/.test(extra))
        return "Pick the friends you think will restart.";
      return /cache config:\s+v2/.test(extra)
        ? "Check who came back."
        : "Your guess is in.";
    case 3: {
      const waiting = f.units.filter((u) => plain(f, u) === "Waiting").length;
      if (unit("ui")?.blocked)
        return waiting === 1
          ? "One friend is waiting for a reply."
          : waiting + " friends are waiting for a reply.";
      if (unit("ui") && plain(f, unit("ui")) === "Answered")
        return "A reply made it back.";
      return "The friends are getting ready.";
    }
    case 4:
      if (/no request yet/.test(extra))
        return "The vault is waiting for a request.";
      if (/handled at priority (\d+)/.test(extra))
        return +extra.match(/handled at priority (\d+)/)[1] < 40
          ? "The request needs a bigger boost."
          : "The request got a boost.";
      break;
    case 5:
      if (extra.includes('"STALE'))
        return "The old driver is giving stale readings.";
      if (extra.includes('"FRESH'))
        return unit("thermod")?.pid
          ? "Both drivers are here. Fresh readings are coming."
          : "The new driver is sending fresh readings.";
      break;
    case 6:
      if (unit("alarm")?.blocked === "logger")
        return "The alarm is stuck waiting for a reply.";
      if (extra.includes("notify=pulse"))
        return "The alarm can send without waiting.";
      break;
    case 7:
      if (/porter reports:\s*denied/.test(extra))
        return "The hardware is still locked.";
      if (/porter reports:\s*granted/.test(extra))
        return "The hardware is open.";
      break;
    case 8:
      if (/untrusted=[^\n]+: ran/.test(extra))
        return "A planted program slipped through.";
      if (extra.includes("Operation not permitted"))
        return "The planted program was turned away.";
      break;
  }
  return "Check the puzzle in the console.";
}
const desktopPositions = {
  1: [[50, 52]],
  2: [
    [32, 53],
    [68, 48],
  ],
  3: [
    [22, 55],
    [50, 39],
    [78, 54],
  ],
  4: [
    [14, 42],
    [37, 62],
    [62, 46],
    [86, 59],
  ],
  5: [
    [10, 55],
    [30, 41],
    [50, 54],
    [70, 39],
    [90, 52],
  ],
  6: [
    [52, 30],
    [9, 54],
    [25, 66],
    [40, 61],
    [69, 65],
    [88, 54],
  ],
};
const smallPositions = {
  1: [[50, 48]],
  2: [
    [24, 47],
    [76, 54],
  ],
  3: [
    [17, 35],
    [50, 73],
    [83, 35],
  ],
  4: [
    [23, 27],
    [75, 28],
    [25, 77],
    [75, 75],
  ],
  5: [
    [16, 31],
    [50, 27],
    [84, 31],
    [72, 76],
    [29, 78],
  ],
  6: [
    [50, 22],
    [16, 30],
    [84, 30],
    [18, 77],
    [50, 73],
    [83, 77],
  ],
};
const hues = [0, 100, 195, 52, 283, 150];
const small = matchMedia("(max-width:600px)");
const friends = new Map(),
  threads = new Map();
let shown = null,
  picked = "";

function makeFilters() {
  // Tint the mint body only, retaining the face, cheeks, highlights and envelope colours.
  hues.forEach((angle, i) => {
    if (!angle) return;
    const filter = svg("filter", {
      id: "fur-" + i,
      "color-interpolation-filters": "sRGB",
    });
    filter.append(
      svg("feColorMatrix", {
        in: "SourceGraphic",
        type: "matrix",
        values: "0 0 0 0 0  0 0 0 0 0  0 0 0 0 0  -5 5 0 0 -0.12",
        result: "mint",
      }),
      svg("feColorMatrix", {
        in: "SourceGraphic",
        type: "hueRotate",
        values: angle,
        result: "tinted",
      }),
      svg("feComposite", {
        in: "tinted",
        in2: "mint",
        operator: "in",
        result: "fur",
      }),
    );
    const merge = svg("feMerge", {});
    merge.append(
      svg("feMergeNode", { in: "SourceGraphic" }),
      svg("feMergeNode", { in: "fur" }),
    );
    filter.append(merge);
    $("filters").append(filter);
  });
  // The caretaker has a turquoise patch on its cap and a coral rescue float.
  const hat = svg("filter", {
    id: "caretaker-cap",
    primitiveUnits: "objectBoundingBox",
    "color-interpolation-filters": "sRGB",
  });
  hat.append(
    svg("feColorMatrix", {
      in: "SourceGraphic",
      type: "matrix",
      values: "0 0 0 0 0.15  0 0 0 0 0.63  0 0 0 0 0.63  4 -4 0 0 -0.55",
      x: 0.44,
      y: 0.2,
      width: 0.16,
      height: 0.12,
      result: "patch",
    }),
  );
  const patch = svg("feMerge", {});
  patch.append(
    svg("feMergeNode", { in: "SourceGraphic" }),
    svg("feMergeNode", { in: "patch" }),
  );
  hat.append(patch);
  $("filters").append(hat);
}
makeFilters();
function links(f) {
  const alive = new Set(f.units.filter((u) => u.pid).map((u) => u.name)),
    result = [];
  for (const u of f.units) {
    if (!u.pid) continue;
    if (u.parent === "slm" && alive.has("slm"))
      result.push({ a: "slm", b: u.name, type: "care" });
    if (u.blocked && alive.has(u.blocked))
      result.push({ a: u.name, b: u.blocked, type: "wait" });
  }
  return result;
}
function createFriend(name) {
  const button = html("button", "friend"),
    body = html("span", "body"),
    cut = html("span", "paper-cut"),
    sprite = html("img", "sprite");
  button.type = "button";
  sprite.alt = "";
  sprite.draggable = false;
  const mark = html("span", "actor-mark"),
    restart = html("img"),
    sweat = html("img", "sweat"),
    label = html("span", "state"),
    deed = html("span", "deed"),
    deedIcon = html("img"),
    deedText = html("span");
  deedIcon.alt = "";
  deed.append(deedIcon, deedText);
  deed.hidden = true;
  sweat.src = icon("droplet");
  sweat.alt = "";
  restart.src = icon("repeat-2");
  restart.alt = "";
  mark.append(restart);
  mark.hidden = true;
  sweat.hidden = true;
  cut.append(sprite, sweat);
  body.append(cut, mark, deed);
  button.append(body, label);
  button.addEventListener("click", () => {
    picked = picked === name ? "" : name;
    button.classList.remove("patted");
    void button.offsetWidth;
    button.classList.add("patted");
    highlight();
  });
  $("friends").append(button);
  return { button, body, cut, sprite, mark, sweat, label, deed, deedIcon, deedText };
}
function highlight() {
  for (const [name, a] of friends) {
    const selected = name === picked;
    a.button.classList.toggle("picked", selected);
    a.button.setAttribute("aria-pressed", selected);
  }
  for (const t of threads.values())
    t.node.classList.toggle(
      "muted",
      !!picked && picked !== t.a && picked !== t.b,
    );
}
function newRope(edge) {
  const node = svg("g", { class: "rope-group" });
  const appearances =
    edge.type === "wait"
      ? [
          { stroke: "#6b4751", "stroke-width": 7 },
          { stroke: "#f5ad83", "stroke-width": 4.5 },
          { stroke: "#fff0c5", "stroke-width": 2.3, "stroke-dasharray": "4 9" },
        ]
      : [{ stroke: "#497c76", "stroke-width": 3.2, "stroke-dasharray": "5 9" }];
  const paths = appearances.map((attrs) =>
    svg("path", { class: "rope", ...attrs }),
  );
  node.append(...paths);
  $("strings").append(node);
  return { ...edge, node, paths };
}
function layout(animate = false) {
  if (!shown?.units?.length) return;
  const f = shown,
    n = f.units.length,
    w = $("field").clientWidth,
    h = $("field").clientHeight;
  const slots = (small.matches ? smallPositions : desktopPositions)[n];
  const maxWidth = small.matches
    ? { 1: 0.52, 2: 0.4, 3: 0.3, 4: 0.32, 5: 0.275, 6: 0.255 }[n] || 0.22
    : { 1: 0.25, 2: 0.215, 3: 0.18, 4: 0.15, 5: 0.145, 6: 0.125 }[n] || 0.115;
  const maxHeight = small.matches
    ? n >= 4
      ? 0.38
      : 0.64
    : n === 6
      ? 0.37
      : n > 3
        ? 0.51
        : 0.64;
  const size = Math.min(w * maxWidth, h * maxHeight);
  const positions = new Map();
  f.units.forEach((u, i) => {
    const [x, y] = slots?.[i] || [
      12 + (i % 5) * 19,
      25 + Math.floor(i / 5) * 46,
    ];
    const a = friends.get(u.name);
    a.button.style.left = x + "%";
    a.button.style.top = y + "%";
    a.button.style.setProperty("--size", size + "px");
    positions.set(u.name, {
      x: (w * x) / 100,
      y: (h * y) / 100 - a.label.offsetHeight / 2,
    });
  });
  const keys = new Set();
  for (const edge of links(f)) {
    const key = [edge.type, edge.a, edge.b].join("/");
    keys.add(key);
    const t = threads.get(key) || newRope(edge);
    threads.set(key, t);
    const a = positions.get(t.a),
      b = positions.get(t.b),
      dir = Math.sign(b.x - a.x) || 1;
    const gap = Math.abs(b.x - a.x),
      inset = Math.min(size * 0.31, gap * 0.18);
    const ax = a.x + dir * inset,
      bx = b.x - dir * inset;
    const ay = a.y + (t.type === "care" ? size * 0.16 : 0),
      by = b.y + size * 0.08;
    const sag = Math.min(h * 0.27, Math.max(18, gap * 0.13));
    const d =
      "M" +
      ax +
      " " +
      ay +
      " C" +
      (ax + (bx - ax) * 0.26) +
      " " +
      (ay + sag) +
      " " +
      (bx - (bx - ax) * 0.23) +
      " " +
      (by + sag) +
      " " +
      bx +
      " " +
      by;
    for (const p of t.paths) p.setAttribute("d", d);
    if (edge.type === "wait")
      friends.get(t.a).cut.style.transform = dir < 0 ? "scaleX(-1)" : "";
  }
  for (const [key, t] of threads) {
    if (keys.has(key)) continue;
    threads.delete(key);
    if (animate && !matchMedia("(prefers-reduced-motion:reduce)").matches) {
      t.node.classList.add("loose");
      t.node.addEventListener("animationend", () => t.node.remove(), {
        once: true,
      });
    } else t.node.remove();
  }
  highlight();
}
function resetGarden() {
  friends.clear();
  threads.clear();
  $("friends").replaceChildren();
  $("strings").replaceChildren();
  picked = "";
  shown = null;
}
function render(f) {
  if (!f || !Number.isInteger(f.level) || (f.level && !Array.isArray(f.units)))
    return;
  const prev = shown;
  if (
    !prev ||
    f.level !== prev.level ||
    (prev.result !== "NOT YET" && f.result === "NOT YET")
  )
    resetGarden();
  shown = f;
  put("goal", goals[f.level] || "Help the friends.");
  put("level-title", f.title || "Scenes");
  const result =
    f.result === "WON" ? "won" : f.result === "LOST" ? "lost" : "pending";
  if ($("stage").dataset.result !== result) {
    $("stage").classList.remove("verdict-change");
    void $("stage").offsetWidth;
    $("stage").classList.add("verdict-change");
  }
  $("stage").dataset.result = result;
  put(
    "result",
    result === "won"
      ? "WON!"
      : result === "lost"
        ? "LOST!"
        : f.level
          ? "Not yet"
          : "Waiting",
  );
  $("award-icon").src =
    result === "lost"
      ? art("raincloud.jpg")
      : icon(result === "won" ? "sparkles" : "ellipsis");
  put("reason", explanation(f));
  if (!f.level) return;
  for (const [name, a] of friends)
    if (!f.units.some((u) => u.name === name)) {
      a.button.remove();
      friends.delete(name);
    }
  const done = deeds(f);
  f.units.forEach((u, i) => {
    const state = plain(f, u),
      a = friends.get(u.name) || createFriend(u.name);
    friends.set(u.name, a);
    const caretaker = u.name === "slm" && !!u.pid;
    const pose = caretaker
      ? "slm"
      : state === "Idle"
        ? "sleeping"
        : state === "Unknown"
          ? "paused"
          : state.toLowerCase();
    const source = art("critter-" + pose + ".png");
    if (a.sprite.getAttribute("src") !== source) a.sprite.src = source;
    a.cut.style.transform = "";
    a.sprite.style.filter = caretaker
      ? "url(#caretaker-cap)"
      : hues[i % hues.length]
        ? "url(#fur-" + (i % hues.length) + ")"
        : "none";
    a.button.style.setProperty("--tilt", (i % 2 ? 2 : -2) + "deg");
    a.button.style.setProperty("--delay", -0.21 * i + "s");
    a.sweat.hidden = state !== "Busy";
    a.mark.hidden = !u.pid || u.gen < 2;
    a.button.dataset.state = state;
    a.label.replaceChildren(html("span", "who", u.name), " · " + state);
    const deed = done[u.name];
    a.deed.hidden = !deed;
    if (deed) {
      a.deed.dataset.kind = deed.kind;
      a.deedIcon.src = icon(deed.kind === "signal" ? "zap" : "x");
      a.deedText.textContent = deed.text;
    }
    a.button.setAttribute(
      "aria-label",
      (caretaker ? "Caretaker " : "") +
        u.name +
        ", " +
        state +
        (a.mark.hidden ? "" : ", restarted") +
        (deed ? ", " + deed.text : ""),
    );
    const old =
      prev?.level === f.level && prev.units?.find((v) => v.name === u.name);
    if (old && old.pid !== u.pid) {
      a.button.classList.remove("rejoined", "exited");
      void a.button.offsetWidth;
      a.button.classList.add(u.pid ? "rejoined" : "exited");
    }
  });
  layout(true);
}
new ResizeObserver(() => layout()).observe($("field"));
small.addEventListener("change", () => layout());
$("stage").addEventListener("click", (e) => {
  if (!e.target.closest(".friend")) {
    picked = "";
    highlight();
  }
});
