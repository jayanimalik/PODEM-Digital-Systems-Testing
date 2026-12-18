# ECE 6140 Final Project
# Run PODEM for all required faults

Set-Location $PSScriptRoot

Get-Content .\required_faults.txt | ForEach-Object {

    if ($_.Trim() -ne "") {

        $parts = $_.Trim() -split '\s+'

        $circuit = $parts[0]
        $net = $parts[1]
        $stuck = $parts[2]

        Write-Output "========================================"
        Write-Output "Circuit: $circuit"

        .\podem.exe $circuit $net $stuck

        Write-Output ""
    }

} | Tee-Object -FilePath .\podem_results.txt


# Display verification summary

$passed = @(
    Select-String -Path .\podem_results.txt `
                  -Pattern "Deductive verification: PASS"
).Count

$failed = @(
    Select-String -Path .\podem_results.txt `
                  -Pattern "Deductive verification: FAIL"
).Count

$undetectable = @(
    Select-String -Path .\podem_results.txt `
                  -Pattern "UNDETECTABLE"
).Count


Write-Host ""
Write-Host "========== FINAL SUMMARY =========="
Write-Host "Verified faults: $passed"
Write-Host "Failed verification: $failed"
Write-Host "Undetectable faults: $undetectable"
Write-Host "Results saved to podem_results.txt"