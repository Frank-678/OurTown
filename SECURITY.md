# Security Policy

Please do not publish exploitable crashes, unsafe scenario/parser behavior, path-handling flaws, or future plugin-loader vulnerabilities before maintainers can investigate. Share a minimal reproducer and affected version privately through the repository's security-advisory channel once one is configured.

Current source extensions are linked by the application developer. The engine does not load arbitrary shared libraries at runtime. A future binary plugin system must define signature/trust policy, capability boundaries, ABI versioning, resource limits, and failure isolation before it is enabled for untrusted content.

Never attach secrets, platform credentials, personal data, or non-public production logs to an issue. Audit logs contain exact typed input and should be reviewed before sharing.
