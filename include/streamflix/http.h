#ifndef STREAMFLIX_HTTP_H
#define STREAMFLIX_HTTP_H

#include <stddef.h>

#include "streamflix/provider.h"

#define SF_HTTP_MAX_BODY (128u * 1024u)

/* Initializes Vita networking, HTTP and SSL once. TLS verification stays enabled. */
SfProviderResult sf_http_init(void);
void sf_http_shutdown(void);

/* Pure host-testable policy: only absolute HTTPS URLs with a valid authority. */
int sf_http_url_is_allowed(const char *url);
int sf_http_url_same_origin(const char *left, const char *right);

/*
 * Performs a bounded HTTPS GET. auth_header may be NULL; when supplied it is
 * sent as the Authorization header. The caller owns the response buffer.
 */
SfProviderResult sf_http_get(
    const char *url,
    const char *auth_header,
    char *response,
    size_t response_capacity,
    size_t *response_size,
    int *http_status
);

#endif
