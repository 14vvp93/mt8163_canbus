# Original UPG metadata regression and semantic boundary

Baseline 2c76bd4; offline #96 passed. Reviewed RAISE_HEADER_FIELDS_RECOVERED, RAISE_HEADER_MASK_VERIFIED, RAISE_HEADER_PARAMETER_SPACE and corpus status. Prior Mazda/VW/Toyota results are historical; only the Mazda binary is retained as the SHA-pinned archival fixture in this repository. No new VW/Toyota bytes acquired in this pass.

Added an offline regression for actual original Mazda bytes: SHA, five metadata values, exact header reconstruction, decoded identity equality at file 18A0, independent enumeration of all 128 masks deriving key from known payload length rather than assumed NUL, one-byte corruption and truncation diagnostics. The independent candidate uses decoded payload sum and actual length as constraints; it is not a reconstruction of loader logic. The historical three-image data establish that the tag is not constrained by the codec. No evidence that it is optional or that loader validates it. No new tag derivation claimed.

Further semantic work needs an independent original corpus or loader bytes; repeating exhaustive key/tag codec checks is low value. Do not treat additive checksum as authentication, or metadata match as update compatibility. No modified image output or device operation. New CI pending. Next: audit remaining boot metadata readers and collect discriminating physical evidence.

**Later evidence:** [Stock IAP reverse audit](N12_STOCK_IAP_REVERSE.md) supersedes the missing-loader/TAG assumption for the exact pinned third-party loader; actual installed-device compatibility and recovery remain unverified.
