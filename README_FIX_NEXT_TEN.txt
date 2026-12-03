FRAKTALFAKTUR NSE-B NEXT TEN -- FIX1

Fixes the bundled integration self-test's stale catalogue boundary.
The 266-entry catalogue has extra drivers 18..265, but the previous test
incorrectly required the final driver to be 255. It therefore failed on
every platform even when the candidate parity checks passed. FIX1 checks
the actual last driver, 265, while retaining the complete test suite.

The per-driver CPU_PARITY report now displays FAIL if the compared serial
and parallel image hashes differ. No mathematical renderer formulas are
changed. See VALIDATION_FIX_NEXT_TEN.txt for the FIX1 test results.

Native Windows compilation, GUI, audio and GPU execution must still be
verified on the target computer. If the runner stops at SELF_TEST=FAIL,
send build.log starting at the first SELF_TEST_FAIL line.
