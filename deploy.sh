#!/usr/bin/env bash
set -eo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BAR="${1:-$SCRIPT_DIR/build/device/BB10VideoPlayer-unsigned.bar}"
SSH_CFG="${SSH_CFG:-E:/bb10/tools/ssh_bb10.cfg}"

PKG_ID="testDev_bb10videoplayer"
REMOTE_BAR="/var/android/${PKG_ID}.bar"
JOB_FILE="/pps/system/installer/upd/current/job.${PKG_ID}.bar"

if [[ ! -f "$BAR" ]]; then
    echo "BAR file not found: $BAR" >&2
    exit 1
fi

if ! command -v scp &> /dev/null || ! command -v ssh &> /dev/null; then
    echo "scp/ssh not found." >&2
    exit 1
fi

echo "--> Uploading $BAR to $REMOTE_BAR"
scp -F "$SSH_CFG" "$BAR" "bb10:$REMOTE_BAR"

echo "--> Submitting PPS install job"
ssh -F "$SSH_CFG" bb10 "__root /bin/sh -c ': > $JOB_FILE; printf \"action::install\\npackage_location::$REMOTE_BAR\\nextras::\\n\" > $JOB_FILE; chmod 777 $JOB_FILE'"

echo "Install request submitted. Watch the phone for installation progress."
