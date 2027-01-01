# Security Policy

## Reporting a vulnerability
Do not disclose exploitable details, private account data, or credentials in public Issues or Pull Requests.

Use GitHub's private **Report a vulnerability** / Security Advisory flow when available. Otherwise contact the repository owner through the contact methods on https://github.com/Ivan-VHS. Include affected versions, impact, reproduction steps, and a suggested mitigation where possible.

## Security-sensitive areas
Potreby handles native code, assets, manifests, build outputs, and platform integrations. Changes must validate untrusted asset paths and metadata, avoid unsafe archive extraction, keep build tools and generated binaries separate from source, and avoid committing credentials or private user data.

Reports are triaged as promptly as practical. No response or remediation timeframe is guaranteed. Please allow maintainers to investigate and coordinate a fix before public disclosure.
