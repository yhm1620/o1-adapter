*** Settings ***
Library    Process
Library    OperatingSystem

*** Variables ***
${LOG_FILE}    yang_validation.log

*** Test Cases ***
Run Pyang Lint Strict Validation
    ${result}=    Run Process
    ...    pyang -p . --lint --strict LatestYangFiles/*.yang
    ...    shell=True
    ...    stdout=${LOG_FILE}
    ...    stderr=STDOUT
    Should Be Equal As Integers    ${result.rc}    0

