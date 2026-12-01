#!/bin/bash
# Builds the submission ZIP from an explicit allowlist (nothing is deleted from the project).
#   bash tools/package_zip.sh [OUTPUT_FOLDER]       default output folder: ~/Downloads/D2_submission
# Result: <OUTPUT_FOLDER>/25I-3057_25I-3117_SE-D.zip containing the folder 25I-3057_25I-3117_SE-D/
cd "$(dirname "$0")/.." || exit 1
REPO="$PWD"; NAME="25I-3057_25I-3117_SE-D"; OUT="${1:-$HOME/Downloads/D2_submission}"
STAGE="$(mktemp -d)/$NAME"; mkdir -p "$STAGE" "$OUT"
[ -f docs/report_d2/Vault_Heist_D2_Report.pdf ] || { echo "the report PDF is missing: run bash docs/report_d2/make_pdf.sh"; exit 1; }
RS="rsync -a --exclude=.DS_Store --exclude=__MACOSX"
cp README.md CMakeLists.txt run.sh "$STAGE"/
cp docs/report_d2/Vault_Heist_D2_Report.pdf "$STAGE"/
$RS src tests levels assets "$STAGE"/
mkdir -p "$STAGE/tools/dev/scripts" "$STAGE/docs"
cp tools/evidence.cpp "$STAGE/tools/"
cp tools/dev/run_script.sh tools/dev/check_layout.py "$STAGE/tools/dev/"
cp tools/dev/scripts/*.txt "$STAGE/tools/dev/scripts/"          # (the recording scripts in scripts/showcase are not copied)
cp docs/TEST_REPORT.md docs/EXECUTION_EVIDENCE.md docs/ADDING_LEVELS.md "$STAGE/docs/"
rm -f "$OUT/$NAME.zip"
( cd "$(dirname "$STAGE")" && zip -r -X -q "$OUT/$NAME.zip" "$NAME" )
echo "$OUT/$NAME.zip"; echo "staging folder: $STAGE"
