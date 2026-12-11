/**
 * © 2026 AO Kaspersky Lab
 */

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <coresrv/nk/transport-kos.h>
#include <coresrv/handle/handle_api.h>
#include <services/handle/if_connection.h>
#include <coresrv/dcm/dcm_api.h>
#include <coresrv/dcm/helpers/connect.h>

#include <echo/Pingable.idl.h>

#define EXAMPLE_VALUE_TO_SEND 777

static const char *EndpointType = "echo.Pingable";

static Handle ConnectToServer(const char *endpointType)
{
    /* Create connection to DCM service. */
    Retcode rc = DcmInit();
    if (rc != rcOk)
    {
        fprintf(stderr, "Failed to connect to DCM service with error = %d\n", rc);
        return INVALID_HANDLE;
    }

    /* Connet to any server that implements endpoint with specified type. */
    Handle handle = INVALID_HANDLE;
    rc            = DcmConnectAny(endpointType, &handle);
    DcmFini();
    if (rc != rcOk)
    {
        fprintf(stderr, "Failed to connect to server with error = %d\n", rc);
        return INVALID_HANDLE;
    }
    return handle;
}

static void PingServer(Handle handle, int times)
{
    /* Initialize IPC transport for interaction with the server program. */
    NkKosTransport transport;
    NkKosTransport_Init(&transport, handle, NK_NULL, 0);

    /**
     * Initialize the proxy object by specifying the transport (&transport).r
     * Each method of the proxy object will be implemented by sending a request to the server.
     */
    echo_Pingable_proxy proxy;
    echo_Pingable_proxy_init(&proxy, &transport.base, INVALID_RIID);

    /* Request and response structures. */
    echo_Pingable_Ping_req req;
    echo_Pingable_Ping_res res;

    /* Test loop. */
    req.value = EXAMPLE_VALUE_TO_SEND;
    for (int i = 0; i < times; ++i)
    {
        /**
         * Call the Ping interface method.
         * The Server will be sent a request for calling the Ping method of the
         * echo.Pingable interface with the value argument. The calling thread is locked
         * until a response is received from the server.
         */
        if (echo_Pingable_Ping(&proxy.base, &req, NULL, &res, NULL) == rcOk)
        {
            /**
             * Print the result value contained in the response
             * (result is the output argument of the Ping method).
             */
            fprintf(stderr, "result = %d\n", (int)res.result);
            /**
             * Assign the received value to the value argument
             * to be resent to the server in the next iteration.
             */
            req.value = res.result;
        }
        else
        {
            fprintf(stderr, "Failed to call echo_Pingable.Ping()\n");
        }
    }
}

/* Client program entry point. */
int main(void)
{
    fprintf(stderr, "Hello I'm client\n");

    Handle handle = ConnectToServer(EndpointType);
    if (handle == INVALID_HANDLE)
    {
        return EXIT_FAILURE;
    }

    PingServer(handle, 10);

    KnHandleClose(handle);
    return EXIT_SUCCESS;
}
