#!/bin/bash
# Makes the PS1 disc image on Linux and macOS, with the Python of the release (runtime/).
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1

if [ "$(uname)" = Darwin ]; then
    python=runtime/python-$(uname -m)/bin/python3
    # A release downloaded with a browser is quarantined: this script was allowed to run, so may the Python beside it.
    [ -x "$python" ] && xattr -dr com.apple.quarantine runtime 2>/dev/null
else
    python=runtime/python/bin/python3
fi
if [ ! -x "$python" ]; then
    echo "$python is missing or cannot run: extract the whole archive of your system again."
    read -r -p "Press Return to close." _
    exit 1
fi
unset PYTHONHOME PYTHONPATH PYTHONSTARTUP TCL_LIBRARY TK_LIBRARY    # settings of another Python or Tcl
export PYTHONNOUSERSITE=1
exec "$python" installer/setup.py "$@"
