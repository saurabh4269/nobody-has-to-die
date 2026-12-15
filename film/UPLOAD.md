# Upload and submit checklist

For the person who publishes Nobody Has To Die. The repo is
https://github.com/saurabh4269/nobody-has-to-die (remote `github`), and the clone line in the codelab
already points at it. Two placeholders are left. Fill them on `main`, then rebuild the publish branch.

## 1. Upload the film

- File: the final film (today `film/kill9-film_v2.mp4`, 2:18, 1920x1080; it was made under the earlier
  name, kill -9: The Game).
- Title: `Nobody Has To Die: QNX 8.0 process puzzles`.
- Description: paste the "Upload description" section of `film/README.md` (the paragraph and the
  disclosures), then add the repo link as the last line.
- Copy the video's URL for step 2.

## 2. Fill in the placeholders

| File:line | Now | Replace with |
|---|---|---|
| `WRITEUP.md:10` | `` `<YouTube URL>` `` | the video URL from step 1 (and the film's file name, if it changed) |
| `WRITEUP.md:11` | `` `<coordinator's pick; Developer Tooling fits>` `` | the Devpost category you pick |

Check that nothing is left. This should print nothing:

```bash
git grep -n -E '<OWNER>|<GitHub URL>|<YouTube URL>|coordinator.s pick' -- . ':!film/UPLOAD.md'
```

## 3. Commit, rebuild the publish branch, push

```bash
git commit -m "Fill in video link and category" -- WRITEUP.md
../../shared/make-publish-branch.sh .        # from projects/kill9: prints OK and the push command
git push github publish:main                 # push only the publish branch, never main or --all
```

## 4. Devpost form

Copy the fields from `WRITEUP.md`: name, tagline, repo, video, category and prize tracks (Best Codelab
bonus, Community Choice), then each section. The disclosures section stays as it is.
