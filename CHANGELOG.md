# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to
[Semantic Versioning](https://semver.org/spec/v2.0.0.html). No version has been released yet.

## [Unreleased]

### Added

- `TwistMuxNode`, `JointStateMuxNode` and their base `MuxNode`, moved out of [srf-engine](https://github.com/dooboostore-robotics/srf-engine) with their tests and the twist_mux doc (were `srf_engine::nodes::`, headers `srf_engine/nodes/`; now `srf_mux::`, headers `srf_mux/nodes/`). Node names, topics, parameters and behaviour are unchanged.

### Fixed

- Destroying a node inside a running Context while one of its callbacks was running could touch members already freed: the mux nodes now wait for their callbacks first.
