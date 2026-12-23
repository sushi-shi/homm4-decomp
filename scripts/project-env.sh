# Sourced by both devshells once HOMM4_DIR is set, before any tool runs.
#
# A shell entered from another project (HoMM1 to HoMM3) leaves its variables
# behind: homm3's MSVC_DIR once rebuilt the shared header mirror from another
# compiler's headers under a running build, and its objdiff shim on PATH made
# Wine search a slow disk for every program. Drop all of it.
for homm4_name in $(env | sed -n 's/^\(HOMM[A-Za-z0-9_]*\)=.*/\1/p') MSVC_DIR OLDPWD; do
    case $homm4_name in
        HOMM4_*) ;;
        *) unset "$homm4_name" ;;
    esac
done
unset homm4_name
PATH=$(printf %s "$PATH" | tr : '\n' | grep -v '/build/objdiff-shim$' | paste -sd: -)
export PATH
export PYTHONDONTWRITEBYTECODE=1
export PYTHONPATH="$HOMM4_DIR/scripts"
