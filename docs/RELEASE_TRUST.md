# Windows release trust

The Windows build can optionally sign `Potreby.exe` with Authenticode and generate a GitHub artifact provenance attestation for the portable ZIP. These controls identify the publisher and the build source; they do not turn off SmartScreen, Microsoft Defender, or other antivirus scanning.

## Enable publisher signing

Create these GitHub Actions repository secrets:

- `WINDOWS_SIGNING_CERT_BASE64`: Base64-encoded PFX containing a valid trusted code-signing certificate and private key.
- `WINDOWS_SIGNING_CERT_PASSWORD`: password for the PFX.

Optional Actions variable: `WINDOWS_SIGNING_TIMESTAMP_URL` (defaults to `http://timestamp.digicert.com`).

Create the Base64 value locally in PowerShell:

```powershell
[Convert]::ToBase64String([IO.File]::ReadAllBytes(".\publisher.pfx"))
```

Add the secrets in **Settings → Secrets and variables → Actions**. Never commit the PFX, password, or private key. The workflow signs only on pushes or manual runs on `main`; pull requests and feature branches do not receive the signing secrets.

The helper writes the PFX to a temporary location outside the checkout, verifies the certificate's validity and Code Signing EKU, imports it into the temporary current-user certificate store, signs with SHA-256 and an RFC 3161 timestamp, verifies the result, and removes the temporary certificate and PFX. Without both secrets it reports signing as skipped; the EXE remains unsigned.

## Verify a downloaded package

Verify the SHA-256 checksum:

```powershell
Get-FileHash .\Potreby-0.5.0-Windows-x86_64.zip -Algorithm SHA256
```

Extract the package and check the publisher signature:

```powershell
Get-AuthenticodeSignature .\Potreby.exe | Format-List Status, StatusMessage, SignerCertificate
```

Verify the GitHub attestation:

```powershell
gh attestation verify .\Potreby-0.5.0-Windows-x86_64.zip -R Ivan-VHS/Potreby
```

SmartScreen reputation still depends on publisher and file reputation and can take time to establish. Antivirus vendors independently inspect files. For a false positive, submit the exact file and its SHA-256 hash through the relevant vendor's official review channel; do not disable protection for users.
