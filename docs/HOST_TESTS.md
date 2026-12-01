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
