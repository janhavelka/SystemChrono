# Security Policy

## Supported Versions

| Version | Status |
| --- | --- |
| 1.2.0 | Current release |
| 1.1.x | Supported |
| 1.0.x | Supported |

## Reporting a Vulnerability

Report suspected vulnerabilities privately to the maintainer at
[info@thymos.cz](mailto:info@thymos.cz). Keep vulnerability details out
of public issues. Include the affected version, a description, steps to
reproduce, potential impact and any suggested fixes.

We will acknowledge receipt within 48 hours and aim to provide a fix or mitigation within 14 days for critical issues.

## Scope

The library has no networking or persistent storage. It never sets the
platform clock. On generic Arduino platforms, clock reads update an internal
wrap tracker. Follow the guidance under **Other Arduino platforms** in the
[README](README.md).
The timing APIs and caller-buffer formatters use no heap allocation.
Arduino `String` helpers may allocate.

## Security Best Practices for Users

- Always validate external inputs
- Use hardware watchdogs in production deployments
- Keep dependencies updated
