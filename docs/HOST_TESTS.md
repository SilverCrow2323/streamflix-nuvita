# Host-side catalogue verification

The host regression harness compiles only the platform-independent catalogue and provider-registry modules. It does not substitute for the VitaSDK build or a device test.

Run locally:

```sh
cc -std=c99 -Wall -Wextra -Wpedantic -Werror -Iinclude \
  src/catalog/catalog.c \
  src/providers/provider_registry.c \
  tests/host_smoke.c \
  -o /tmp/streamflix-host-smoke
/tmp/streamflix-host-smoke
```

The tests cover bounded catalogue enumeration, provider-scoped identity, ASCII case-insensitive search, output-capacity handling, and the rule that research-only providers remain PLANNED. The placeholder catalogue is still not a live provider catalogue.

## Bounded search output

The host harness also places a one-item output buffer between sentinel byte ranges and searches a catalogue containing more matches than the supplied capacity. The test verifies that exactly one record is written and both adjacent sentinel ranges remain unchanged. A query at the documented maximum length is accepted for evaluation; over-limit input is rejected without modifying the output buffer.
