# Nobody Has To Die: the film's look (from Critter Garden, `ui/v2/`)

The film is the garden. The garden is a printed picture book: vinyl stickers on a gouache meadow, cream die-cut edges,
rounded Nunito, chunky ink outlines with a hard offset shadow, and a pink gingham tablecloth around the book.
Every title, lower-third, transition and the end card are made from those same parts, so the film never looks like a
template laid over the product. Paths below are relative to `projects/kill9/ui/v2/`.

## Tokens to reuse (copy these values exactly)

From `style.css:13-20` (`:root`):

| Token | Value | Used in the film for |
|---|---|---|
| `--ink` | `#35283a` | all text, 2.5–3 px outlines, console text |
| `--paper` | `#fff8e9` | book page, console pane background, end card |
| `--lip` | `#c399b1` | rewind tracking line, divider rules |
| `--pink` | `#eed1df` | soft fills behind lower-thirds |
| `--sky` | `#c9e8e7` | console pane top strip |
| `--mint` | `#a3e2c7` | (spare) |

Literal colours used by components (cite: `style.css` line):

| Role | Value | Source |
|---|---|---|
| Gingham tablecloth | `#f5e6e2` base, stripes `#e8c5d04f`, 34 px squares | `style.css:31-35` |
| Book shadow stack | `0 7px 0 #b796a7, 0 10px 0 var(--ink), 0 16px 26px #80617727` | `style.css:73-76` |
| Goal/title text stroke | `#fff9ed`, text `#35283b`, drop shadow `#425e5c50` | `style.css:208-217` |
| Label pill (lower-third) | bg `#fff9e8`, shadow `0 3px 0 #63525b`, picked bg `#ffdb8b`, name colour `#6b5a66` | `style.css:320-344` |
| Sticker, signal | `#ffd84d` | `style.css:371-374` |
| Sticker, killed | `#ff8f8f` | `style.css:375-378` |
| Verdict pill, pending | `#ffdd88`, shadow `#9d6e4e` | `style.css:512-527` |
| Verdict pill, WON | `#a1e6bd`, shadow `#72a589`; medal `#fff0a5` / `#658f64` | `style.css:572-586` |
| Verdict pill, LOST | `#d6c6ef`, shadow `#9b88b0`; medal `#e6dbfa` / `#6d5b80` | `style.css:587-604` |
| Restart badge | `#ffeaaa` disc, ink border | `style.css:382-399` |
| Logo tile | `#ffbf8a`, shadow `#a76b68`, rotate −7° | `style.css:115-125` |
| Footer text | Plex, `#645666` | `style.css:630-638` |
| Source dot | replay `#ae7ca1` ring `#ead9e3`; live `#478d6d` ring `#cde8d8` | `style.css:645-655` |
| Lost weather tint | `#60588b1f` over the meadow | `style.css:198-200` |
| Caretaker teal (filter) | ≈ `#26a1a1` (matrix 0.15/0.63/0.63) | `garden.js` `makeFilters()` |

## Fonts (local files, no network)

- **Nunito**, variable weight 200–1000: `assets/fonts/nunito-latin-wght-normal.woff2` (`style.css:1-6`). Titles use weight
  1000 with tracking −0.058em (`#goal`, `style.css:201-218`); labels use 950 with −0.035em; reason lines use 850.
- **IBM Plex Mono** 400: `assets/fonts/ibm-plex-mono-latin-400-normal.woff2` (`style.css:7-12`), declared as family `Plex`.
  It is used for the `kill -9` subtitle (`.wordmark .cmd`, `style.css:107-114`), the footer and the console pane.
- Licences: `assets/fonts/nunito-LICENSE.txt`, `assets/fonts/ibm-plex-mono-LICENSE.txt` (OFL 1.1). Lucide icons: ISC,
  `assets/icons/lucide-static-LICENSE.txt`.
- For agg (if it renders the console), convert the Plex woff2 to TTF (SCRIPT.md, CAPTURE GAP 1). For Remotion, load the woff2 directly with `@font-face`.

## Art and icons to reuse

- Critters: `assets/art/critter-{answered,busy,down,paused,running,sleeping,slm,waiting}.png`.
- Meadow: `assets/art/meadow.jpg`. Raincloud: `assets/art/raincloud.jpg`. Confetti burst: `assets/art/win-burst.png`.
- Icons: `assets/icons/{zap,x,repeat-2,sparkles,droplet,gamepad-2}.svg`.

## Film elements, and what each borrows

### Title (S04) and end-card title
- A clone of `#goal` (`style.css:201-218`):
  - Nunito 1000, `letter-spacing: -0.058em`, ink `#35283b`;
  - `-webkit-text-stroke: 12px #fff9ed` with `paint-order: stroke fill`;
  - `text-shadow: 0 4px 0 #fff9ed`; `filter: drop-shadow(0 4px 0 #425e5c50)`.
- Size 150 px at 1080p.
- Under it, `kill -9` in Plex 28 px at 60% opacity, as `.wordmark .cmd` does (`style.css:107-114`, markup `index.html:20`).
- Entrance: the garden's `award-pop` keyframes (`style.css:605-618`: scale 0.6 rot 5° → 1.12 rot −2° → 1, 0.72 s
  `cubic-bezier(0.16, 0.85, 0.28, 1)`).

### Lower-thirds (S06 `beacon · life 4`, S18 `8 levels · 86 of 86 checks passed`)
- Short "name · value" facts use the critter **label pill** (`.state`, `style.css:320-344`):
  - bg `#fff9e8`, `2.5px solid var(--ink)`, `box-shadow: 0 3px 0 #63525b`;
  - radius `0.85em 0.94em 0.83em 0.92em`; Nunito 950;
  - the name part in `#6b5a66` weight 800, as `.state .who` does;
  - tilt `rotate(-2deg)`.
- The proof line in S18 uses the **verdict pill** in its WON colours (`style.css:512-527` + `:572-579`) at about 46 px, with
  the `sparkles.svg` medal at the left.
- Placement: lower-left, 72 px from the book's inner edge, never over a critter's face or the verdict.
- Entrance: "sticker slap", scale 1.15 → 1 with `rotate(-7deg)` → −2°, 0.25 s, like `.deed` (`style.css:346-363`).

### Console pane (S12, S13, S15, S17)
- A second `.book`-style card (`style.css:63-77`): bg `--paper`, `3px solid var(--ink)`, radius 31 px, and the same shadow
  stack. It sits on the gingham tablecloth.
- A 44 px `--sky` strip at the top carries the `gamepad-2` logo tile.
- Text: Plex 30 px / 1.3, colour `--ink`. ANSI map:
  - 31 → `#974598` (the garden's focus purple);
  - 32 → `#478d6d` (live green);
  - 33 → `#9d6e4e`;
  - 36 → `#26a1a1`;
  - bold → weight via Plex 400 plus text-stroke 0.4 px;
  - dim → 60% opacity.
- Highlights:
  - "Nobody had to die here." gets a highlighter swipe in sticker yellow `#ffd84d` at 70% (S13).
  - Each pidin row gets a small coat-colour chip (S12). The coats come from hue-rotate angles in `garden.js:213` (`hues`), so sample
    each critter's colour from a captured garden frame: teal ui, violet router, coral planner, blue relay, green driver.
  - The `[ok]` ticks flash `#a1e6bd` (S17).
- No black terminal anywhere: the console is a page in the same book.

### Transitions
- **Cold-open rewind (S02 only):** the real frames reversed, plus a 3 px horizontal tracking line in `--lip` that rolls up the
  frame and ±1.5 px horizontal jitter. No colour grading, so the garden stays the garden.
- **Sticker peel (S11 garden → console, and back in S14):**
  - The meadow layer peels from the top-right corner like a vinyl sticker.
  - It shows a cream back face `#fff6e8` (the critters' die-cut edge colour, `style.css:315-317`) and a soft `#52614c36` shadow.
  - 0.9 s out, 0.7 s back.
- **Sticker slap (S18 montage cuts):** each new scene lands with the `award-pop` curve over 0.3 s.
- **Push-ins (S07, S10, S19):** 4–8% over the shot, eased, on the book (never cropping the goal line or the verdict).
- No crossfades, wipes or light leaks. Everything moves like paper and stickers.

### End card (S20)
- Gingham tablecloth (`body`, `style.css:28-41`) with one centred `.book` card.
- Title in the `#goal` style; `kill -9` subtitle in Plex.
- Two critter stickers with their cream die-cut edge (`.paper-cut` filter, `style.css:312-319`): `critter-slm.png` at
  the left and `critter-answered.png` at the right.
- The line `A puzzle game on QNX 8.0 · 8 levels · codelab included` in Nunito 850, `#392d3b`, with the `#reason` stroke
  (`style.css:619-629`).
- The repo URL `github.com/saurabh4269/nobody-has-to-die` in Plex, `#645666`, in a footer like the garden's (`style.css:630-638`).
- The WON confetti burst (`win-burst.png`) either side of the title, masked as `.confetti.left/.right` does (`style.css:557-567`).

### What stays from the UI itself
- The garden's footer `QNX 8.0 · QEMU · simulated hardware` and the `Replay` source dot stay in every garden frame (VIDEO-PLAN allows it).
- The header wordmark now reads **Nobody Has To Die** with `kill -9` as a subtitle (`index.html:20`, commit f7238f7), so the
  garden frames already carry the new name. Don't cover the wordmark.
