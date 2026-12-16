# Changelog

## [Unreleased]

### Changed

- Run Linux smoke tests on native ARM64 and add Ubuntu 26.04 and Fedora 44 to the test matrix.

### Fixed

- Count installed Debian packages through dpkg-query, including packages on hold.

## [1.4.2] - 2026-12-16

### Fixed

- Build the Ubuntu ARM64 tarball and Debian package with the AArch64 toolchain and verify both packaged executables before upload.
- Build Linux release binaries without tuning them to the build host.

## [1.4.1] - 2026-12-15

### Fixed

- Count installed RPM packages on Bazzite and other rpm-ostree systems. [#2](https://github.com/NotKeira/fetchit/issues/2)
- Use a fixed package snapshot for Debian 11 release builds.

## [1.4.0] - 2026-12-15

### Added

- Edit, read and check the configuration from the terminal. Print the build version or locate a saved report.
- Added help, saved reports, configurable sections and a Linux pod mount summary and optional per-mount details.
- Show the build version in the FetchIt banner.

### Changed

- Updated the Debian maintainer contact and moved bug reports to GitHub Issues.

### Fixed

- Report CPU cores and threads separately.
- Exclude kubelet pod mounts from Linux storage output.
- Keep longer storage labels intact and show volumes below 1 GiB in MiB.

## [1.3.2] - 2026-12-15

### Changed

- Reduced allocations when printing system information on Linux and Windows.
- Linux checks each matching DRM device once and stops when it finds a driver.
- Linux stops reading CPU details once it has the model and online processor count.

## [1.3.1] - 2026-04-15

### Added

- Release builds for Linux and Windows, with Debian packages for Debian and Ubuntu.
