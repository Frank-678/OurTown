# Public release checklist

## Required before the first public GitHub release

- Choose and add an explicit open-source license; no license has been selected on the author's behalf.
- Replace temporary project artwork and confirm ownership of every distributed asset.
- Publish tagged source archives and reproducible checksums from CI.
- Run the sanitizer job and supported compiler/OS matrix without warnings.
- Document the security contact and supported release branches.

## Required before loading third-party binary plugins

- Specify a stable C ABI and compatibility negotiation.
- Define permissions for filesystem, network, clock, randomness, and platform services.
- Load untrusted code out of process with resource limits and authenticated packages.
- Make deterministic replay and audit behavior mandatory for gameplay-affecting extensions.

The current extension API is a statically registered C++ integration surface. That is intentional: it is suitable for first-party modules while the binary trust model remains undefined.
