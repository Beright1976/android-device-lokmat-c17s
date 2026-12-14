# Contributing to `android-device-lokmat-c17s`

Project Black Boxx enforces strict hardware-safety, security-honesty, and dependency-accountability standards across the AOSP 10 device tree.

---

## Mandatory Hardware & Safety Gates (Non-Negotiable)

> [!CAUTION]
> **No commits or pull requests may alter C17S thermal policies (`thermal/`, `thermald/`), charging/power behavior, or GPT/dynamic partition geometry (`BoardConfig.mk`) without complete, reproducible physical bench-test evidence.**

Specifically:
- **Thermal & Power Safety:** All thermal policies, trip points, and mitigation parameters exist to protect a wrist-worn device containing phone-class silicon. Unverified changes will be rejected.
- **No ODM Bloat or Blind Stock Porting:** Do not import factory Wiite apps, permissive SELinux rules, or undocumented vendor properties. Every retained configuration must be justified in `docs/`.
- **Honest Security Claims:** Software Keymaster and Gatekeeper must never claim TEE-backed isolation, StrongBox, or hardware-backed attestation.
- **No Private Keys:** Never commit signing keys (`*.pem`, `*.key`, `*.pk8`, `*.jks`) into this repository.

---

## Verification Before Submitting

- Verify kernel prebuilt checksums if `prebuilts/kernel/` is touched:
  ```bash
  (cd prebuilts/kernel && sha256sum -c SHA256SUMS)
  ```
- Confirm `lunch aosp_c17s-userdebug && m` builds cleanly with zero VINTF or SELinux neverallow errors.
- Document any property, init, VINTF, or feature change in the corresponding file under `docs/`.
