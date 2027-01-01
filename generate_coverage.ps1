Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force -Path coverage_html | Out-Null
gcovr --root . `
    --object-directory cmake-build-debug-w-coverage `
    --exclude-throw-branches `
    --exclude-unreachable-branches `
    --filter "src/.*" `
    --html-details coverage_html/index.html `
    --print-summary `
    --gcov-ignore-parse-errors negative_hits.warn
