#!/bin/sh
# JIANT FM for MPC {version}: MPC OS 3.10.1's AUTORUN SCRIPT (Developer mode on) runs this when the drive is
# inserted; YES starts JIANT FM in place of the MPC app (save your project first). NO leaves the MPC as it is.
# To stop being asked: delete this file (JIANT-FM/jiant-fm.sh still starts it over SSH).
D=$(cd "$(dirname "$0")" && pwd)
exec /bin/sh "$D/JIANT-FM/jiant-fm.sh" start
