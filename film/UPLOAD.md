# Upload and submit checklist

For the person who publishes kill -9. Fill everything in on `main` **before** the first push: the public
repo is one squashed commit (`shared/make-publish-branch.sh`), so a change after the push means
rebuilding that branch and force-pushing.

## 1. Decide two names

- `OWNER`: the GitHub user or organisation that will own the repo (for example `my-team`).
- The repo name. The text below assumes `kill9`.

## 2. Upload the film

- File: `film/kill9-film_v2.mp4` (2:18, 1920x1080).
- Title: `kill -9: The Game (QNX 8.0 process puzzles)`.
- Description: paste the "Upload description" section of `film/README.md` (the paragraph and the
  disclosures). Add the repo link (`https://github.com/OWNER/kill9`) as its last line.
- Copy the video's URL for step 3.

## 3. Fill in the placeholders

| File:line | Now | Replace with |
|---|---|---|
| `WRITEUP.md:9` | `` `<GitHub URL>` `` | `https://github.com/OWNER/kill9` |
| `WRITEUP.md:10` | `` `<YouTube URL>` `` | the video URL from step 2 |
| `WRITEUP.md:11` | `` `<coordinator's pick; Developer Tooling fits>` `` | the Devpost category you pick |
| `codelab/kill9-process-puzzles.src.md:59` | `github.com/<OWNER>/kill9.git` | `github.com/OWNER/kill9.git` |
| `codelab/kill9-process-puzzles/kill9-process-puzzles.md:59` | `github.com/<OWNER>/kill9.git` | `github.com/OWNER/kill9.git` |

The two codelab lines are the source and the built copy of the same line. Edit both by hand, or run
this from the repo root, with your owner name in place of `my-team`:

```bash
sed -i '' 's|<OWNER>|my-team|' codelab/kill9-process-puzzles.src.md codelab/kill9-process-puzzles/kill9-process-puzzles.md
```

(On Linux, use `sed -i` without the `''`.) Don't run `tools/build_codelab.py` for this; it would also
replace the codelab's pictures.

Check that nothing is left. This should print nothing:

```bash
git grep -n -E '<OWNER>|<GitHub URL>|<YouTube URL>|coordinator.s pick' -- . ':!film/UPLOAD.md'
```

## 4. Commit, build the public branch, push

```bash
git commit -am "Fill in repo, video and category links"
git remote add origin https://github.com/OWNER/kill9.git   # once; create the empty repo on GitHub first
../../shared/make-publish-branch.sh .        # from projects/kill9: prints OK and the push command
git push -u origin publish:main              # push only the publish branch, never main or --all
```

## 5. Devpost form

Copy the fields from `WRITEUP.md`: name, tagline, repo, video, category and prize tracks (Best Codelab
bonus, Community Choice), then each section. The disclosures section stays as it is.
