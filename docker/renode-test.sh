#!/usr/bin/env sh
# Use Renode's dependency versions without changing west/Twister's Python.
export VIRTUAL_ENV=/opt/renode-venv
export PATH="$VIRTUAL_ENV/bin:$PATH"
exec /usr/bin/renode-test "$@"
