NSE B/D FRACTALS v1.0.0 FIX1

Fixes Windows compilation of src/new_nse_tests.hpp: the test comparison
helper previously used the name near, which collides with a Windows macro.
The helper and its callers now use complex_close. Test conditions are unchanged.
Build and launcher messages identify the current package.

Portable C++17 tests with simulated Windows macros were run. The actual Windows
build, Direct3D execution, and application UI remain to be verified locally.
