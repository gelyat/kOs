/**
 * © 2026 AO Kaspersky Lab
 */

#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdbool.h>
#include <pthread.h>

#include <coresrv/nk/transport-kos.h>
#include <coresrv/handle/handle_api.h>
#include <coresrv/sl/sl_api.h>
#include <services/ocap.h>
#include <services/handle/if_connection.h>
#include <coresrv/dcm/dcm_api.h>
#include <rtl/rtc.h>
#include <kos/task.h>
#include <nk/types.h>
#include <nk/arena.h>

#include <echo/Pingable.idl.h>
#include <echo/Server.edl.h>

static const char *type     = "echo.Pingable";
static const char *endpoint = "Server.responder";
static Handle      listener = INVALID_HANDLE;

/* Type of interface implementing object. */
typedef struct PingableImpl
{
    struct echo_Pingable base; /* Base interface of the object. */
    uint32_t             step; /* Additional parameters. */
} PingableImpl;

/* Implementation of the Ping method. */
static nk_err_t Ping_impl(
    struct echo_Pingable                *self,
    const struct echo_Pingable_Ping_req *req,
    __unused const struct nk_arena      *req_arena,
    struct echo_Pingable_Ping_res       *res,
    __unused struct nk_arena            *res_arena)
{
    PingableImpl *impl = (PingableImpl *)self;
    /**
     * The value received in the client request is incremented by
     * one step and put into the result argument that will be
     * sent to the client in the server response.
     */
    res->result = req->value + impl->step;
    return NK_EOK;
}

/**
 * Constructor of the object implementing the echo_Pingable interface.
 * step is the number by which the input value is increased.
 */
static struct echo_Pingable *CreatePingableImpl(uint32_t step)
{
    /* Table of IPing interface method implementations. */
    static const struct echo_Pingable_ops ops = {.Ping = Ping_impl};

    /* Object implementing the interface. */
    static struct PingableImpl impl = {.base = {&ops}};

    impl.step = step;

    return &impl.base;
}

/* Handler for request from client for dynamic IPC connections to servr's endpoint. */
static void *DynamicConnectionHandler(void *arg)
{
    DcmHandle pubHandle = (DcmHandle)arg;

    char      clientName[DCM_TASK_NAME_SIZE];
    DcmHandle connectionId;
    Retcode   rc =
        DcmListen(pubHandle, INFINITE_TIMEOUT, &connectionId, NULL, clientName, sizeof(clientName));
    DcmCloseHandle(pubHandle);
    if (rc != rcOk)
    {
        fprintf(stderr, "Failed to call DcmListen with error = %d\n", rc);
        pthread_exit((void *)EXIT_FAILURE);
    }

    Handle callableHandle = INVALID_HANDLE;
    rc                    = KnHandleCreateUserObjectEx(
        HANDLE_TYPE_USER_FIRST,
        OCAP_IPC_CALL | OCAP_HANDLE_TRANSFER,
        NULL,
        listener,
        echo_Server_Server_responder_iid,
        &callableHandle);
    if (rc != rcOk)
    {
        fprintf(stderr, "Failed to call KnHandleCreateUserObjectEx with error = %d\n", rc);
        DcmCloseHandle(connectionId);
        pthread_exit((void *)EXIT_FAILURE);
    }

    rc = DcmAcceptEndpointConnection(connectionId, nk_handle_desc(callableHandle, NK_SAME));
    KnHandleClose(callableHandle);
    DcmCloseHandle(connectionId);
    if (rc != rcOk)
    {
        fprintf(stderr, "Failed to call DcmAcceptEndpointConnection with error = %d\n", rc);
        pthread_exit((void *)EXIT_FAILURE);
    }

    pthread_exit((void *)0);
    return NULL;
}

/* Handler for IPC request from client to servr's endpoint. */
static void *RequestHandler(__attribute__((unused)) void *arg)
{
    /* Initialize IPC transport. */
    NkKosTransport transport;
    NkKosTransport_Init(&transport, listener, NK_NULL, 0);

    /**
     * Prepare the structure of the request to the Server program: constant
     * part and arena. None of the methods of the Server program has
     * sequence-type arguments, so only constant parts of the
     * request and response are used. Arenas are effectively unused. However,
     * valid arenas of the request and response must be passed to
     * server transport methods (nk_transport_recv, nk_transport_reply) and
     * to the server_entity_dispatch method.
     */
    echo_Server_entity_req req;
    char                   req_buffer[echo_Server_entity_req_arena_size];
    struct nk_arena req_arena = NK_ARENA_INITIALIZER(req_buffer, req_buffer + sizeof(req_buffer));

    /* Prepare the response structure: constant part and arena. */
    echo_Server_entity_res res;
    char                   res_buffer[echo_Server_entity_res_arena_size];
    struct nk_arena res_arena = NK_ARENA_INITIALIZER(res_buffer, res_buffer + sizeof(res_buffer));

    /**
     * Initialize the echo_Responder component dispatcher. 3 is the value of the step,
     * which is the number by which the input value is increased.
     */
    echo_Responder_component component;
    echo_Responder_component_init(&component, CreatePingableImpl(3));

    /* Initialize the dispatcher of the Server program. */
    echo_Server_entity entity;
    echo_Server_entity_init(&entity, &component);

    /* Dispatch loop implementation. */
    do
    {
        /* Reset the buffer containing the request and response. */
        nk_req_reset(&req);
        nk_arena_reset(&req_arena);
        nk_arena_reset(&res_arena);

        /* Wait for a request for the server program. */
        if (nk_transport_recv(&transport.base, &req.base_, &req_arena) != NK_EOK)
        {
            fprintf(stderr, "nk_transport_recv error\n");
        }
        else
        {
            /**
             * Process the received request by calling the Ping_impl implementation
             * of the requested Ping interface method.
             */
            echo_Server_entity_dispatch(&entity, &req.base_, &req_arena, &res.base_, &res_arena);
        }

        /* Send response. */
        if (nk_transport_reply(&transport.base, &res.base_, &res_arena) != NK_EOK)
        {
            fprintf(stderr, "nk_transport_reply error\n");
        }
    }
    while (true);

    pthread_exit((void *)0);
    return NULL;
}

// -------------------------------------------------------------
int main()
{
    fprintf(stderr, "Hello I'm server\n");

    /* Create the server IPC handle. */
    KosTask *self = KosTaskGetSelf();
    if (self == RTL_NULL)
    {
        fprintf(stderr, "Failed to call KosTaskGetSelf\n");
        return EXIT_FAILURE;
    }
    Handle serverHandle = KosTaskGetHandle(self);
    KosTaskPut(self);

    Retcode rc = rcOk;
    if ((rc = KnHandleCreateListener(&listener)) != rcOk)
    {
        fprintf(stderr, "Failed to call KnHandleCreateListener with error = %d\n", rc);
        return EXIT_FAILURE;
    }

    /* Connet to DCM and publish services. */
    if ((rc = DcmInit()) != rcOk)
    {
        fprintf(stderr, "Failed to call DcmInit with error = %d\n", rc);
        return EXIT_FAILURE;
    }

    DcmHandle pubHandle;
    if ((rc = DcmPublishEndpoint(type, endpoint, serverHandle, &pubHandle)) != rcOk)
    {
        fprintf(stderr, "Failed to call DcmPublishEndpoint with error = %d\n", rc);
        DcmFini();
        return EXIT_FAILURE;
    }

    /**
     * Start two threads dyconThread to handle requests for dynamic connections to server's
     * endpoint, and handlerThread to handle request to servers's ednpoint methods.
     */
    pthread_t handlerThread;
    pthread_t dyconThread;
    int       res = pthread_create(&handlerThread, NULL, RequestHandler, NULL);

    if (res != 0)
    {
        fprintf(stderr, "Failed to call pthread_create with error = %d\n", res);
        DcmCloseHandle(pubHandle);
        DcmFini();
        return EXIT_FAILURE;
    }

    res = pthread_create(&dyconThread, NULL, DynamicConnectionHandler, (void *)pubHandle);
    if (res != 0)
    {
        fprintf(stderr, "Failed to call pthread_create with error = %d\n", res);
        DcmCloseHandle(pubHandle);
        DcmFini();
        return EXIT_FAILURE;
    }

    pthread_join(dyconThread, NULL);
    pthread_join(handlerThread, NULL);

    DcmFini();
    return EXIT_SUCCESS;
}
