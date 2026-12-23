#!/bin/sh
# Resolve the live checkout before a shell/CLI creates generated artifacts.
# Filesystem markers work in ordinary checkouts, worktrees and source archives.
#
#   project-root.sh [DIR]   the checkout containing DIR (default $PWD)
#   project-root.sh --select
#       the `homm4` wrapper's choice (homm4.core.root applies the same rule):
#       the checkout containing $PWD wins over an inherited HOMM4_DIR that
#       names another checkout, with one warning on stderr. HOMM4_DIR_FORCE=1
#       keeps HOMM4_DIR; outside any checkout HOMM4_DIR is used.
homm4_root() {
    homm4_search_dir=$(CDPATH= cd -- "$1" 2>/dev/null && pwd -P) || return 1
    while :; do
        if [ -f "$homm4_search_dir/flake.nix" ] &&
           [ -f "$homm4_search_dir/config/project.toml" ] &&
           [ -f "$homm4_search_dir/config/units.toml" ] &&
           [ -d "$homm4_search_dir/scripts/homm4" ]; then
            printf '%s\n' "$homm4_search_dir"
            return 0
        fi
        [ "$homm4_search_dir" = / ] && return 1
        homm4_search_dir=${homm4_search_dir%/*}
        [ -n "$homm4_search_dir" ] || homm4_search_dir=/
    done
}

homm4_no_root() {
    printf '%s\n' 'homm4: no project root above the requested directory; run inside the checkout or set HOMM4_DIR for the CLI.' >&2
    exit 1
}

if [ "${1-}" != --select ]; then
    homm4_root "${1:-$PWD}" || homm4_no_root
    exit 0
fi

homm4_here=$(homm4_root "$PWD") || homm4_here=
if [ -z "${HOMM4_DIR-}" ]; then
    [ -n "$homm4_here" ] || homm4_no_root
    printf '%s\n' "$homm4_here"
    exit 0
fi
if [ -z "$homm4_here" ] || [ "${HOMM4_DIR_FORCE-}" = 1 ]; then
    homm4_root "$HOMM4_DIR" || homm4_no_root
    exit 0
fi
homm4_named=$(homm4_root "$HOMM4_DIR") || homm4_named=
if [ "$homm4_named" != "$homm4_here" ]; then
    printf 'homm4: HOMM4_DIR=%s is a different checkout than the current directory'"'"'s; using %s (set HOMM4_DIR_FORCE=1 to keep HOMM4_DIR)\n' \
        "$HOMM4_DIR" "$homm4_here" >&2
fi
printf '%s\n' "$homm4_here"
