# Development rules

- Work exclusively in this repository on `main`, Raise RZ-MZD05 / Pocket Link N12, Mazda 3 BK. The old public_worker branch is a pinned evidence archive; do not modify it for this project.
- Read docs/STATUS.md, docs/ROADMAP.md and the research index before changes. Update status and evidence with each substantial batch.
- Check every workflow for every commit; inspect failures/cancellations and fix them before proceeding. No force pushes. Prefer cohesive batches and simple efficient code.
- Research-only: no hardware transmission, flashable installation images, flashing, purchases or production MT8163 Tools changes without explicit authorization and recovery qualification.
- Cite evidence, distinguish confirmed source instructions from inferred physical meaning, do not repeat finished experiments. Documentation English; user reports Ukrainian.

- Use Java 17 / JDK 17 for new Android host code; retain Android 9 (minSdk 28) compatibility. Validate Android APIs and desugaring separately from JVM tests.

- Current user priority: adapter firmware and recovery. Defer new Android host implementation until requested; continue existing host regressions.

- Current implementation phase: develop the stock-preserving V0113 application in large cohesive packages. Keep owner V0112 as recovery evidence; preserve stock behavior and add qualified features incrementally. Track unresolved branches/data and deployment gates. Use GitHub and GitHub Actions exclusively for changes, analysis, computation and testing.

- User priority: clean final firmware with only required functionality. Keep exploratory diagnostics and alternative unqualified decoders isolated from runtime unless needed for a specific validated function. Retain evidence and regressions; do not remove necessary safety/freshness handling.
