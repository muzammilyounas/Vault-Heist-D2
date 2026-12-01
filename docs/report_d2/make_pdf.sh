#!/bin/bash
# Regenerates Vault_Heist_D2_Report.pdf from report.html (needs Google Chrome; run from anywhere): bash docs/report_d2/make_pdf.sh
cd "$(dirname "$0")" || exit 1
CHROME="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
"$CHROME" --headless=new --disable-gpu --no-pdf-header-footer --print-to-pdf="Vault_Heist_D2_Report.pdf" "file://$PWD/report.html" 2>/dev/null
echo "Wrote $PWD/Vault_Heist_D2_Report.pdf"
