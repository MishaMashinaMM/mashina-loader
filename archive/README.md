# Historical development assets

The earlier experimental RAM loaders, fixtures and firmware-specific tests are no longer separate firmware build targets. The exact original source, workflows and Makefile remain available in Git history at the [v0.1.0 tag](https://github.com/MishaMashinaMM/mashina-loader/tree/v0.1.0).

- fixtures/: source for the earlier USB/RAM proofs.
- sum1/: former exact-release validation code, retained for host regression tests only.
- workflows/: historic one-time public release workflow; it is intentionally not an active Actions workflow.

Current developer entry points are documented in [docs/BUILDING.md](../docs/BUILDING.md). The released binaries are not modified by this reorganization.
