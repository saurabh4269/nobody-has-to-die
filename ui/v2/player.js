"use strict";
// Each cue points to an actual recording. The label names that moment for the scene picker.
const scenes = [
  ["undying-start", "A", 5, "On duty"],
  ["undying-respawn", "A", 16, "Back again"],
  ["undying-won", "A", 44, "Stopped"],
  ["domino-start", "E", "pending", "First guess"],
  ["domino-lost", "E", "lost", "Wrong guess"],
  ["domino-won", "E", "won", "Right guess"],
  ["gridlock-blocked", "B", 10, "Tangled"],
  ["gridlock-lost", "B", 23, "Friend down"],
  ["gridlock-won", "B", 48, "Reply arrived"],
  ["crown-refused", "C", 6, "Locked"],
  ["crown-won", "C", 12, "Opened"],
  ["owners-stale", "C", 20, "Stale readings"],
  ["owners-overlap", "C", 24, "Fresh readings"],
  ["owners-won", "C", 31, "Swapped"],
  ["pulses-blocked", "C", 41, "Stuck"],
  ["pulses-won", "C", 52, "Pings delivered"],
  ["ability-denied", "D", 6, "Access denied"],
  ["ability-won", "D", 14, "Access granted"],
  ["untrusted-ran", "D", 23, "Sneaked in"],
  ["untrusted-won", "D", 38, "Kept out"],
];
const parameters = new URLSearchParams(location.search);
const serverFeedURL = parameters.has("live") ? location.href : null;
let currentTake = [],
  index = -1,
  playing = false,
  timer = 0,
  sceneId = "",
  liveSource = null;
const frameAt = (frames, t) =>
  Math.max(
    0,
    frames.findLastIndex(([time]) => time <= t),
  );
function cueIndex(frames, at) {
  if (typeof at === "number") return frameAt(frames, at);
  return frames.findIndex(([, f]) =>
    at === "pending"
      ? f.level === 2 &&
        f.units.every((u) => u.pid) &&
        /cache config:\s+v1/.test(f.extra)
      : f.result === at.toUpperCase(),
  );
}
function playbackButton() {
  $("play").hidden = !!liveSource || currentTake.length < 2;
  $("play").querySelector("img").src = icon(playing ? "pause" : "play");
  const label = playing ? "Pause recording" : "Play recording";
  $("play").setAttribute("aria-label", label);
  $("play").title = label;
}
function stop() {
  playing = false;
  clearTimeout(timer);
  playbackButton();
}
function moveTo(frames, at) {
  resetGarden();
  currentTake = frames;
  index = at;
  render(frames[index][1]);
  playbackButton();
}
function playNext() {
  if (index >= currentTake.length - 1) {
    stop();
    return;
  }
  const target = index + 1,
    remaining = playEpoch + currentTake[target][0] * 1000 - performance.now();
  timer = setTimeout(
    () => {
      if (!playing) return;
      index = target;
      render(currentTake[index][1]);
      sceneId = "";
      playNext();
    },
    Math.max(0, remaining),
  );
}
let playEpoch = 0;
function start() {
  if (!currentTake.length) return;
  if (index === currentTake.length - 1) moveTo(currentTake, 0);
  playing = true;
  playbackButton();
  playEpoch = performance.now() - currentTake[index][0] * 1000;
  playNext();
}
$("play").onclick = () => (playing ? stop() : start());
function setSource(text, isLive = false) {
  put("source", text);
  document.querySelector(".source").classList.toggle("live", isLive);
}
function scene(id, updateAddress = false) {
  const cue = scenes.find((row) => row[0] === id);
  if (!cue) return false;
  const frames = K9_RECORDINGS[cue[1]],
    at = cueIndex(frames, cue[2]);
  if (at < 0) return false;
  if (liveSource) {
    liveSource.close();
    liveSource = null;
  }
  stop();
  sceneId = id;
  setSource("Replay");
  moveTo(frames, at);
  window.__k9ready = true;
  if (updateAddress) {
    const url = new URL(location.href);
    url.search = "";
    url.searchParams.set("scene", id);
    history.replaceState(null, "", url);
  }
  return true;
}
function openDialog(title) {
  put("dialog-title", title);
  $("dialog-content").replaceChildren();
  $("drawer").setAttribute("aria-labelledby", "dialog-title");
  if (!$("drawer").open) $("drawer").showModal();
}
$("close").onclick = () => $("drawer").close();
$("drawer").addEventListener("click", (e) => {
  if (e.target === $("drawer")) {
    const r = $("drawer").getBoundingClientRect();
    if (
      e.clientX < r.left ||
      e.clientX > r.right ||
      e.clientY < r.top ||
      e.clientY > r.bottom
    )
      $("drawer").close();
  }
});
$("library").onclick = () => {
  openDialog("Choose a scene");
  let previousLevel;
  for (const [id, take, at, label] of scenes) {
    const frames = K9_RECORDINGS[take],
      i = cueIndex(frames, at);
    if (i < 0) continue;
    const f = frames[i][1];
    if (previousLevel !== f.level) {
      $("dialog-content").append(html("h3", "scene-group", f.title));
      previousLevel = f.level;
    }
    const row = html("button", "scene", label);
    row.setAttribute("aria-current", id === sceneId);
    const arrow = html("img");
    arrow.alt = "";
    arrow.src = icon(id === sceneId ? "circle-check" : "arrow-up-right");
    row.append(arrow);
    row.onclick = () => {
      scene(id, true);
      $("drawer").close();
    };
    $("dialog-content").append(row);
  }
  if (serverFeedURL && !liveSource) {
    const row = html("button", "scene", "Live garden");
    row.onclick = () => {
      location.assign(serverFeedURL);
    };
    $("dialog-content").append(row);
  }
};
function live() {
  stop();
  currentTake = [];
  sceneId = "";
  render({ level: 0 });
  setSource("Connecting");
  liveSource = new EventSource("/events");
  playbackButton();
  liveSource.onmessage = (ev) => {
    try {
      const frame = JSON.parse(ev.data);
      render(frame);
      setSource(
        parameters.has("recorded") ? "Replay" : "Live",
        !parameters.has("recorded"),
      );
      window.__k9ready = true;
    } catch {
      setSource("Invalid frame");
    }
  };
  liveSource.onerror = () => setSource("Reconnecting");
}
async function externalReplay(url) {
  const response = await fetch(url);
  if (!response.ok) throw Error("Take unavailable");
  const text = await response.text(),
    frames = [];
  for (const line of text.split("\n")) {
    const pos = line.indexOf("K9 {");
    if (pos < 0) continue;
    const stamp = line.slice(0, pos).trim();
    frames.push([
      stamp ? Number(stamp) : frames.length * 0.5,
      JSON.parse(line.slice(pos + 3)),
    ]);
  }
  if (!frames.length) throw Error("No K9 frames in take");
  const at = parameters.has("at") ? Number(parameters.get("at")) : null;
  moveTo(frames, at === null ? 0 : frameAt(frames, at));
  setSource("Replay");
  window.__k9ready = true;
  if (at === null) {
    window.__k9t0 = Date.now();
    playing = true;
    playbackButton();
    playEpoch = performance.now();
    index = -1;
    playNext();
  }
}
if (parameters.has("replay"))
  externalReplay(parameters.get("replay")).catch((e) => {
    render({ level: 0 });
    setSource("Replay unavailable");
    put("reason", e.message);
  });
else if (parameters.has("live") && location.protocol !== "file:") live();
else if (!scene(parameters.get("scene") || "gridlock-blocked")) {
  render({ level: 0 });
  setSource("Unknown scene");
  put("reason", "Choose a scene.");
}
