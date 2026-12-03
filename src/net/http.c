#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/net/http.h>
#include <psp2/libssl.h>
#include <psp2/sysmodule.h>

#include "streamflix/http.h"

#define SF_NET_MEMORY_SIZE (2u * 1024u * 1024u)
#define SF_HTTP_POOL_SIZE  (1u * 1024u * 1024u)
#define SF_SSL_POOL_SIZE   (1u * 1024u * 1024u)

static void *g_net_memory;
static int g_https_module_loaded;
static int g_net_initialized;
static int g_netctl_initialized;
static int g_http_initialized;
static int g_ssl_initialized;
static int g_http_ready;

void sf_http_shutdown(void)
{
    if (g_ssl_initialized) {
        sceSslTerm();
        g_ssl_initialized = 0;
    }
    if (g_http_initialized) {
        sceHttpTerm();
        g_http_initialized = 0;
    }
    if (g_netctl_initialized) {
        sceNetCtlTerm();
        g_netctl_initialized = 0;
    }
    if (g_net_initialized) {
        sceNetTerm();
        g_net_initialized = 0;
    }
    free(g_net_memory);
    g_net_memory = NULL;

    if (g_https_module_loaded) {
        sceSysmoduleUnloadModule(SCE_SYSMODULE_HTTPS);
        g_https_module_loaded = 0;
    }

    g_http_ready = 0;
}

SfProviderResult sf_http_init(void)
{
    SceNetInitParam net_params;
    int result;

    if (g_http_ready) {
        return SF_PROVIDER_OK;
    }

    result = sceSysmoduleLoadModule(SCE_SYSMODULE_HTTPS);
    if (result < 0) {
        return SF_PROVIDER_ERR_NETWORK;
    }
    g_https_module_loaded = 1;

    g_net_memory = malloc(SF_NET_MEMORY_SIZE);
    if (g_net_memory == NULL) {
        sf_http_shutdown();
        return SF_PROVIDER_ERR_CAPACITY;
    }

    memset(&net_params, 0, sizeof(net_params));
    net_params.memory = g_net_memory;
    net_params.size = SF_NET_MEMORY_SIZE;
    net_params.flags = 0;

    result = sceNetInit(&net_params);
    if (result < 0) {
        sf_http_shutdown();
        return SF_PROVIDER_ERR_NETWORK;
    }
    g_net_initialized = 1;

    result = sceNetCtlInit();
    if (result < 0) {
        sf_http_shutdown();
        return SF_PROVIDER_ERR_NETWORK;
    }
    g_netctl_initialized = 1;

    result = sceHttpInit(SF_HTTP_POOL_SIZE);
    if (result < 0) {
        sf_http_shutdown();
        return SF_PROVIDER_ERR_NETWORK;
    }
    g_http_initialized = 1;

    result = sceSslInit(SF_SSL_POOL_SIZE);
    if (result < 0) {
        sf_http_shutdown();
        return SF_PROVIDER_ERR_NETWORK;
    }
    g_ssl_initialized = 1;

    result = sceHttpsEnableOption(
        SCE_HTTPS_FLAG_SERVER_VERIFY |
        SCE_HTTPS_FLAG_CN_CHECK |
        SCE_HTTPS_FLAG_NOT_AFTER_CHECK |
        SCE_HTTPS_FLAG_NOT_BEFORE_CHECK |
        SCE_HTTPS_FLAG_KNOWN_CA_CHECK
    );
    if (result < 0) {
        sf_http_shutdown();
        return SF_PROVIDER_ERR_NETWORK;
    }

    g_http_ready = 1;
    return SF_PROVIDER_OK;
}

static int sf_http_header_valid(const SfHttpStreamHeader *header)
{
    size_t name_length = 0, value_length = 0, i;
    if (header == NULL) return 0;
    while (name_length < sizeof(header->name) && header->name[name_length] != '\0') ++name_length;
    while (value_length < sizeof(header->value) && header->value[value_length] != '\0') ++value_length;
    if (name_length == 0 || name_length >= sizeof(header->name) ||
        value_length == 0 || value_length >= sizeof(header->value)) return 0;
    for (i = 0; i < name_length; ++i) {
        unsigned char ch = (unsigned char)header->name[i];
        if (ch <= 32 || ch >= 127 || ch == ':') return 0;
    }
    for (i = 0; i < value_length; ++i) {
        if (header->value[i] == '\r' || header->value[i] == '\n') return 0;
    }
    return 1;
}

SfProviderResult sf_http_get_with_headers(
    const char *url, const SfHttpStreamHeader *headers, size_t header_count,
    char *response, size_t response_capacity, size_t *response_size,
    int *http_status
)
{
    int template_id = -1, connection_id = -1, request_id = -1;
    int result, status = 0, has_accept = 0;
    size_t i, total = 0;
    unsigned long long content_length = 0;
    SfProviderResult provider_result = SF_PROVIDER_ERR_NETWORK;

    if (url == NULL || response == NULL || response_capacity < 2 ||
        response_size == NULL || http_status == NULL ||
        header_count > SF_HTTP_STREAM_HEADER_MAX ||
        (headers == NULL && header_count != 0)) return SF_PROVIDER_ERR_PARSE;

    response[0] = '\0';
    *response_size = 0;
    *http_status = 0;
    if (!sf_http_url_is_allowed(url)) return SF_PROVIDER_ERR_PARSE;
    for (i = 0; i < header_count; ++i) {
        if (!sf_http_header_valid(&headers[i])) return SF_PROVIDER_ERR_PARSE;
        if (strcmp(headers[i].name, "Accept") == 0) has_accept = 1;
    }

    provider_result = sf_http_init();
    if (provider_result != SF_PROVIDER_OK) return provider_result;
    provider_result = SF_PROVIDER_ERR_NETWORK;
    template_id = sceHttpCreateTemplate("Streamflix NuVita/0.1", SCE_HTTP_VERSION_1_1, 1);
    if (template_id < 0) goto cleanup;

    if (sceHttpSetResolveTimeOut(template_id, 10u * 1000u * 1000u) < 0 ||
        sceHttpSetConnectTimeOut(template_id, 15u * 1000u * 1000u) < 0 ||
        sceHttpSetSendTimeOut(template_id, 20u * 1000u * 1000u) < 0 ||
        sceHttpSetRecvTimeOut(template_id, 20u * 1000u * 1000u) < 0 ||
        sceHttpSetAutoRedirect(template_id, 1) < 0) goto cleanup;

    if (!has_accept && sceHttpAddRequestHeader(template_id, "Accept", "*/*", SCE_HTTP_HEADER_ADD) < 0) goto cleanup;
    for (i = 0; i < header_count; ++i) {
        if (sceHttpAddRequestHeader(template_id, headers[i].name,
                headers[i].value, SCE_HTTP_HEADER_ADD) < 0) goto cleanup;
    }

    connection_id = sceHttpCreateConnectionWithURL(template_id, url, 0);
    if (connection_id < 0) goto cleanup;
    request_id = sceHttpCreateRequestWithURL(connection_id, SCE_HTTP_METHOD_GET, url, 0);
    if (request_id < 0) goto cleanup;
    result = sceHttpSendRequest(request_id, NULL, 0);
    if (result < 0) goto cleanup;
    result = sceHttpGetStatusCode(request_id, &status);
    if (result < 0) goto cleanup;
    *http_status = status;
    if (status == 401 || status == 403) {
        provider_result = SF_PROVIDER_ERR_UNAUTHORIZED;
        goto cleanup;
    }
    if (status < 200 || status >= 300) goto cleanup;

    result = sceHttpGetResponseContentLength(request_id, &content_length);
    if (result >= 0 && content_length >= response_capacity) {
        provider_result = SF_PROVIDER_ERR_CAPACITY;
        sceHttpAbortRequest(request_id);
        goto cleanup;
    }
    while (total < response_capacity - 1) {
        int bytes = sceHttpReadData(request_id, response + total,
            (unsigned int)(response_capacity - 1 - total));
        if (bytes < 0) {
            sceHttpAbortRequest(request_id);
            goto cleanup;
        }
        if (bytes == 0) break;
        total += (size_t)bytes;
    }
    if (total == response_capacity - 1) {
        provider_result = SF_PROVIDER_ERR_CAPACITY;
        sceHttpAbortRequest(request_id);
        goto cleanup;
    }
    response[total] = '\0';
    *response_size = total;
    provider_result = SF_PROVIDER_OK;

cleanup:
    if (request_id >= 0) sceHttpDeleteRequest(request_id);
    if (connection_id >= 0) sceHttpDeleteConnection(connection_id);
    if (template_id >= 0) sceHttpDeleteTemplate(template_id);
    return provider_result;
}

SfProviderResult sf_http_get(
    const char *url, const char *auth_header, char *response,
    size_t response_capacity, size_t *response_size, int *http_status
)
{
    SfHttpStreamHeader header;
    if (auth_header == NULL || auth_header[0] == '\0') {
        return sf_http_get_with_headers(url, NULL, 0, response,
            response_capacity, response_size, http_status);
    }
    memset(&header, 0, sizeof(header));
    snprintf(header.name, sizeof(header.name), "%s", "Authorization");
    if (snprintf(header.value, sizeof(header.value), "%s", auth_header) < 0 ||
        strlen(auth_header) >= sizeof(header.value)) return SF_PROVIDER_ERR_CAPACITY;
    return sf_http_get_with_headers(url, &header, 1, response,
        response_capacity, response_size, http_status);
}
