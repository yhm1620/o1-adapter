#!/bin/bash
# SPDX-License-Identifier: MIT

set -e

echo "Running YANG lint validation..."

pyang -p . --lint --strict ./yang/*.yang ./available-yangs/*.yang > yang_validdation.log

echo "Validation successful."
