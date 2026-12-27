# Corresponding source for the v0.1.0 binaries

This source bundle contains the exact application and packaging/build sources used for the physically tested resident binary and the updated USB stage.

- mashina-loader-resident/: source at e6ef90b6c0ba135f4c32b20b6f65bc9ee645e553 (GPL-3.0-only).
- mashina-loader-stage/: source at 15f15340c7a858fb55f81aaf825b7bf388827dfd (GPL-3.0-only), the updated USB-stage build. See its Phase 9B workflow and Makefile.
- m-bootloader/: upstream revision 6e6aeaa62cda3bcb8dc6487d684b00c6f480379f (MIT).

The build uses the pinned pi32v2 LLVM release pi32v2-23.1.7-2, pi32v2 Rust release pi32v2-1.100.0-1, and Upkr at a9e56d9d50d1f64cab7590f2c584a12b173e7715. Exact install, verification, patch and build instructions are in mashina-loader-resident/.github/workflows/phase10-resident.yml and mashina-loader-resident/phase2/prepare.py. The workflow expects upstream checked out inside the project as upstream/. For local builds place the upstream source there and use a Git checkout at its pinned revision to reproduce the version string. Source can also be obtained from the original repositories at the exact revisions above, with the original Git metadata.

Build provenance and binary SHA-256 checks are in the binary ZIP. The release-preparation workflow only repackages and verifies the two already tested artifacts; it does not recompile or publish a release.
