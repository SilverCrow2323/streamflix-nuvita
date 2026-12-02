#include <stdlib.h>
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

SfProviderResult sf_http_get(
    const char *url,
    const char *auth_header,
    char *response,
    size_t response_capacity,
    size_t *response_size,
    int *http_status
)
{
    int template_id = -1;
    int connection_id = -1;
    int request_id = -1;
    int result;
    int status = 0;
    size_t total = 0;
    unsigned long long content_length = 0;
    SfProviderResult provider_result = SF_PROVIDER_ERR_NETWORK;

    if (url == NULL || response == NULL || response_capacity < 2 ||
        response_size == NULL || http_status == NULL) {
        return SF_PROVIDER_ERR_PARSE;
    }

    response[0] = '\0';
    *response_size = 0;
    *http_status = 0;

    if (!sf_http_url_is_allowed(url)) {
        return SF_PROVIDER_ERR_PARSE;
    }

    provider_result = sf_http_init();
    if (provider_result != SF_PROVIDER_OK) {
        return provider_result;
    }
    provider_result = SF_PROVIDER_ERR_NETWORK;

    template_id = sceHttpCreateTemplate(
        "Streamflix NuVita/0.1",
        SCE_HTTP_VERSION_1_1,
        1
    );
    if (template_id < 0) {
        goto cleanup;
    }

    if (sceHttpSetResolveTimeOut(template_id, 10u * 1000u * 1000u) < 0 ||
        sceHttpSetConnectTimeOut(template_id, 15u * 1000u * 1000u) < 0 ||
        sceHttpSetSendTimeOut(template_id, 20u * 1000u * 1000u) < 0 ||
        sceHttpSetRecvTimeOut(template_id, 20u * 1000u * 1000u) < 0 ||
        sceHttpSetAutoRedirect(template_id, 0) < 0) {
        goto cleanup;
    }

    if (sceHttpAddRequestHeader(
            template_id, "Accept", "*/*", SCE_HTTP_HEADER_ADD
        ) < 0) {
        goto cleanup;
    }

    if (auth_header != NULL && auth_header[0] != '\0') {
        if (sceHttpAddRequestHeader(
                template_id, "Authorization", auth_header, SCE_HTTP_HEADER_ADD
            ) < 0) {
            goto cleanup;
        }
    }

    connection_id = sceHttpCreateConnectionWithURL(template_id, url, 0);
    if (connection_id < 0) {
        goto cleanup;
    }

    request_id = sceHttpCreateRequestWithURL(
        connection_id, SCE_HTTP_METHOD_GET, url, 0
    );
    if (request_id < 0) {
        goto cleanup;
    }

    result = sceHttpSendRequest(request_id, NULL, 0);
    if (result < 0) {
        goto cleanup;
    }

    result = sceHttpGetStatusCode(request_id, &status);
    if (result < 0) {
        goto cleanup;
    }
    *http_status = status;

    if (status == 401 || status == 403) {
        provider_result = SF_PROVIDER_ERR_UNAUTHORIZED;
        goto cleanup;
    }
    if (status < 200 || status >= 300) {
        provider_result = SF_PROVIDER_ERR_NETWORK;
        goto cleanup;
    }

    result = sceHttpGetResponseContentLength(request_id, &content_length);
    if (result >= 0 && content_length >= response_capacity) {
        provider_result = SF_PROVIDER_ERR_CAPACITY;
        sceHttpAbortRequest(request_id);
        goto cleanup;
    }

    while (total < response_capacity - 1) {
        int bytes = sceHttpReadData(
            request_id,
            response + total,
            (unsigned int)(response_capacity - 1 - total)
        );

        if (bytes < 0) {
            provider_result = SF_PROVIDER_ERR_NETWORK;
            sceHttpAbortRequest(request_id);
            goto cleanup;
        }
        if (bytes == 0) {
            break;
        }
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
    if (request_id >= 0) {
        sceHttpDeleteRequest(request_id);
    }
    if (connection_id >= 0) {
        sceHttpDeleteConnection(connection_id);
    }
    if (template_id >= 0) {
        sceHttpDeleteTemplate(template_id);
    }

    return provider_result;
}
