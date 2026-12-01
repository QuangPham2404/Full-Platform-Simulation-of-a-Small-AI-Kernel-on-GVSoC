# GVSoC source catalogue

Use this catalogue to locate GVSoC-specific evidence, including online sources when local investigation needs supplementation. Select relevant sources freely; groups describe source roles, not a required investigation order. Check revision compatibility with the active environment.

## A. Framework and integration

### GVSoC Engine
- Repository: https://github.com/gvsoc/gvsoc-engine
- Contains: simulation engine, C++ framework APIs, Python framework support, component lifecycle, ports, interfaces, I/O requests, events, clocks, traces and scheduling semantics.
- Starting locations (verify against the checkout): `engine/include/vp/`, `engine/include/vp/itf/`, corresponding implementation files, `docs/developer_manual/`.
- Evidence role: declarations establish available interfaces; implementation and tests help establish actual behavior.

### GVSoC main distribution
- Repository: https://github.com/gvsoc/gvsoc
- Contains: installation/build setup, top-level integration, repository composition, submodules and their revisions, integration tests.
- Evidence role: identifying the active distribution and dependencies. Framework and model implementations may reside in separate repositories.

## B. Development documentation

### Developer manual
- https://gvsoc-developer.readthedocs.io/en/latest/
- Contains: component models, Python generators, C++ model development, lifecycle, interfaces, events, timing, asynchronous behavior and intended development patterns.

### Official tutorials
- https://gvsoc-developer.readthedocs.io/en/latest/tutorials.html
- Contains: practical examples of system construction, ports, traces, register maps, timing, synchronous/asynchronous I/O, events, multicore systems, clock domains, interconnects, ISS extensions, power, external control and testing.
- Examples illustrate implementation patterns; confirm compatibility with the active version.

### Simulator architecture
- https://gvsoc-developer.readthedocs.io/en/latest/gvsoc_archi.html
- Contains: simulator layers, Python generators, configuration generation, component loading and subsystem relationships.

### Models documentation
- https://gvsoc-developer.readthedocs.io/en/latest/models.html
- Contains: reusable models, utilities, adapters and helper abstractions.

## C. Existing implementations

### GVSoC Core
- Repository: https://github.com/gvsoc/gvsoc-core
- Contains: reusable CPU, memory, interconnect, device and utility models, debugging support and concrete examples of framework usage.
- Evidence role: GVSoC modeling patterns, model reuse and component integration. A single model does not establish universal framework semantics.

### GVSoC PULP
- Repository: https://github.com/gvsoc/gvsoc-pulp
- Contains: PULP-specific processors, platforms, targets, models, examples and tests.
- Evidence role: GVSoC platform modeling and integration examples, not recommendations for SoC architecture. Distinguish PULP-specific behavior from general GVSoC requirements.

## D. Runtime and user operation

### User manual
- https://gvsoc.readthedocs.io/en/latest/
- Contains: simulation launch/configuration, CLI options, tracing, profiling, GDB, memory checking, target control and runtime operation.
- Evidence role: intended user-facing behavior; installed implementation and observed execution help resolve version-specific differences.

## E. Academic context

### GVSoC paper
- https://arxiv.org/abs/2201.08166
- Contains: simulator design goals, event-driven modeling, architecture, simulation philosophy and design-space exploration context.
- Evidence role: GVSoC simulator concepts, not SoC design guidance or authority for current API signatures or CLI options.

## Project-local evidence

The active project's source, build configuration, dependency revisions, tests, patches, generated configuration, logs and traces establish its specific implementation and observed behavior. Distinguish project-specific choices and local modifications from framework-wide requirements.

## Version and access notes

- Repository layouts and documentation paths may change. Discover actual locations in the accessible checkout rather than assuming the paths above exist.
- If documentation and implementation disagree, investigate revision differences, local modifications, intended semantics and possible bugs. Report material unresolved conflicts.
- When local evidence is unavailable, insufficient, or needs verification, consult relevant online sources. Use matching revisions where possible and qualify conclusions that cannot be verified against the active environment.
