#!/bin/sh
# After `git merge engine-complete-3.0`, before the merge is committed: removes again what this branch does not
# have (tools/removed-paths.txt), so that those conflicts need no thought. Run it in the root of the tree.
set -eu
grep -v '^#' tools/removed-paths.txt | while read -r path; do
  [ -n "$path" ] || continue
  if [ -e "$path" ] || git ls-files --error-unmatch -- "$path" >/dev/null 2>&1; then
    git rm -r -q -f --ignore-unmatch -- "$path"
    rm -rf -- "$path"
    echo "removed $path"
  fi
done
