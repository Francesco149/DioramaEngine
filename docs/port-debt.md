# PORT-DEBT registry

Shortcuts living inside port code: stubs, simplified state machines, hard-coded values
standing in for retail logic. Each is a `PORT-DEBT(tag, kind, FUN_<va>)` comment in `src/`
plus a row here. Retire them; never let one silently cap parity.

Kinds: `stub` (call boundary wired, body incomplete), `simplified` (reduced control flow),
`hardcode` (constant where retail computes/sources it), `scaffold` (host plumbing with no
engine counterpart).

| tag | kind | retail fn | where | what's missing |
|---|---|---|---|---|
