# PERIGEE EliteBook harness
    ./scripts/elitebook_harness.sh [--no-upload] [--quick] [--upload-full]
Builds (harness-build/), runs flight_test + client smoke, screenshots all
9 views at 1366x768 + 1024x600 in a sandbox cwd (save/config untouched,
fingerprinted), writes harness-results/<ts>-<host>/summary.txt/json,
bundles .tar.gz, lean-uploads (1366 shots, quantized PNG) to branch
playtest/<ts>-<host> with 3 push retries; bundle packed after upload so
upload.log is inside. Tell Beacon: harness uploaded playtest/...
