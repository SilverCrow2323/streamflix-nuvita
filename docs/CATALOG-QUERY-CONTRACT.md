# Catalogue Search Input Contract

The native catalogue search API accepts bounded, non-empty text queries only. It rejects:

- NULL and empty input;
- input longer than `SF_CATALOG_QUERY_MAX`;
- ASCII control bytes and DEL;
- queries consisting only of ordinary spaces.

The search remains a local printable-ASCII case-insensitive substring filter over the current in-memory catalogue. Bytes above 0x7e are rejected rather than being treated as partially decoded UTF-8. It does not contact providers, fetch metadata or start playback. Provider integration and network transport remain separate milestones.

The host smoke test exercises whitespace-only, newline-bearing and DEL-bearing input, in addition to the existing length and output-buffer boundary checks. A passing host test is not a Vita playback qualification.
