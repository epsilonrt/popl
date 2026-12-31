# Publishing a version

The number follows the changes: `1.4.x` for fixes, `1.x.0` for new functions. An incompatible change needs `2.0.0`.

1. On a branch, write the new number in:
   - `include/popl.hpp`: first comment and `POPL_VERSION`
   - `CMakeLists.txt`: `project(popl VERSION …`
   - `README.md`: the two tags of the installation
   - `CHANGELOG.md`: replace `## Unreleased`. This section becomes the text of the release page
2. Check them: `.github/scripts/check-version vX.Y.Z`
3. Open a pull request to `master`, and merge it when the checks pass.
4. Try the release, nothing is published: on GitHub, *Actions* > *Release* > *Run workflow*, branch `master`.
5. Create the tag. It must be annotated (`-a`), and pushed alone, never with `--tags`:

   ```bash
   git switch master && git pull
   git tag -a vX.Y.Z -m "popl X.Y.Z"
   git push origin vX.Y.Z
   ```

6. After a few minutes, look at the [release page](https://github.com/epsilonrt/popl/releases) and at the [documentation](https://epsilonrt.github.io/popl/).

If the workflow fails because of GitHub (no machine, network), run the failed jobs again. If the version itself is wrong, publish the next number: the tags `v*` cannot be moved nor deleted, because other projects depend on them.
