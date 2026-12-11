#!/usr/bin/env bash
set -euo pipefail

# Reset Framelit's macOS permissions so the first-run flow can be tested again.
# Clears the Screen Recording, Accessibility and Microphone grants, plus the
# app's own "already asked" flags, so the Permissions dialog starts fresh.
#
# Expected usage from repo root (quit Framelit first):
#   scripts/reset-permissions.sh
#
# Optional override:
#   BUNDLE_ID=com.example.Other scripts/reset-permissions.sh

BUNDLE_ID="${BUNDLE_ID:-io.github.mfisher31.Framelit}"

if [[ "$(uname)" != "Darwin" ]]; then
  echo "error: macOS only" >&2
  exit 1
fi

if pgrep -x Framelit >/dev/null; then
  echo "warning: Framelit is running — quit it so it doesn't keep stale permission state" >&2
fi

# Keep going on failure: tccutil errors (-10814) when no app with this bundle ID
# is registered yet, i.e. it has never been launched, so there is nothing to reset.
for service in ScreenCapture Accessibility Microphone; do
  if ! tccutil reset "${service}" "${BUNDLE_ID}" >/dev/null 2>&1; then
    echo "skipped ${service}: ${BUNDLE_ID} not known to macOS yet (nothing to reset)" >&2
  fi
done

# The "permissions" group may not exist yet (no Grant clicked). defaults then
# misleadingly reports "Domain not found", so silence it.
defaults delete "${BUNDLE_ID}" permissions >/dev/null 2>&1 || true

echo "Permissions reset for ${BUNDLE_ID}."
