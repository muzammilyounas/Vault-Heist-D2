#!/bin/bash
# Regenerates Vault_Heist_Report.pdf from report.html (edit the yellow [placeholders] in report.html first).
# Needs Google Chrome (headless). Run from anywhere:  bash docs/report/make_pdf.sh
cd "$(dirname "$0")" || exit 1
CHROME="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
"$CHROME" --headless=new --disable-gpu --no-pdf-header-footer --print-to-pdf="Vault_Heist_Report.pdf" "file://$PWD/report.html" 2>/dev/null
echo "Wrote $PWD/Vault_Heist_Report.pdf"
