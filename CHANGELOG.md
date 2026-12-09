# Changelog

## 1.0.0

First kefoPico release. Based on Pico Launcher Enhanced v1.12.0; see
[Fork notes](docs/FORK.md) for what was removed, added and changed.

### Fixed

- A white screen at boot caused by the library scan pulling in the C++ runtime's
  exception-pool initializer before the launcher's heap exists.
