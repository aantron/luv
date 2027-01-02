// This file is part of Luv, released under the MIT license. See LICENSE.md for
// details, or visit https://github.com/aantron/luv/blob/master/LICENSE.md.



#include <stdlib.h>
#include <string.h>

#define CAML_NAME_SPACE
#include <caml/alloc.h>
#include <caml/bigarray.h>
#include <caml/callback.h>
#include <caml/mlvalues.h>
#include "ctypes_cstubs_internals.h"

#include <uv.h>
#include "helpers.h"



// Trampolines.

// If the trampoline will hold a reference to the callback across a potentially
// -allocating call into the OCaml runtime, it must declare it with:
//
//   CAMLparam0();
//   CAMLlocal1(callback);
//
//   ...
//
//   CAMLdrop;
//
// Otherwise, it can declare it as:
//
//   value callback;
#define GET_REFERENCES(callback_index) \
    value reference_array = *gc_root; \
    callback = Field(reference_array, callback_index);

#define GET_HANDLE_CALLBACK(callback_index) \
    value *gc_root = uv_handle_get_data((uv_handle_t*)c_handle); \
    GET_REFERENCES(callback_index)

#define GET_REQUEST_CALLBACK(callback_index) \
    value *gc_root = uv_req_get_data((uv_req_t*)c_request); \
    GET_REFERENCES(callback_index)

static void luv_after_work_trampoline(uv_work_t *c_request, int status)
{
    caml_acquire_runtime_system();
    value callback;
    GET_REQUEST_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_int(status));
    caml_release_runtime_system();
}

static void luv_alloc_trampoline(
    uv_handle_t *c_handle, size_t suggested_size, uv_buf_t *buffer)
{
    caml_acquire_runtime_system();

    value callback;
    GET_HANDLE_CALLBACK(LUV_ALLOCATE_CALLBACK);

    value bigstring = caml_callback(callback, Val_int((int)suggested_size));

    buffer->base = Caml_ba_data_val(bigstring);
    buffer->len = Caml_ba_array_val(bigstring)->dim[0];

    caml_release_runtime_system();
}

static void luv_async_trampoline(uv_async_t *c_handle)
{
    caml_acquire_runtime_system();
    value callback;
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_unit);
    caml_release_runtime_system();
}

static void luv_check_trampoline(uv_check_t *c_handle)
{
    caml_acquire_runtime_system();
    value callback;
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_unit);
    caml_release_runtime_system();
}

static void luv_close_trampoline(uv_handle_t *c_handle)
{
    caml_acquire_runtime_system();
    value callback;
    GET_HANDLE_CALLBACK(LUV_CLOSE_CALLBACK);
    caml_callback(callback, Val_unit);
    caml_release_runtime_system();
}

static void luv_connect_trampoline(uv_connect_t *c_request, int status)
{
    caml_acquire_runtime_system();
    value callback;
    GET_REQUEST_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_int(status));
    caml_release_runtime_system();
}

static void luv_connection_trampoline(uv_stream_t *c_handle, int status)
{
    caml_acquire_runtime_system();
    value callback;
    GET_HANDLE_CALLBACK(LUV_CONNECTION_CALLBACK);
    caml_callback(callback, Val_int(status));
    caml_release_runtime_system();
}

static void luv_exit_trampoline(
    uv_process_t *c_handle, int64_t exit_status, int term_signal)
{
    caml_acquire_runtime_system();
    CAMLparam0();
    CAMLlocal1(callback);
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback2(
        callback, caml_copy_int64(exit_status), Val_int(term_signal));
    CAMLdrop;
    caml_release_runtime_system();
}

static void luv_fs_trampoline(uv_fs_t *c_request)
{
    caml_acquire_runtime_system();
    value callback;
    GET_REQUEST_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_unit);
    caml_release_runtime_system();
}

static void luv_fs_event_trampoline(
    uv_fs_event_t *c_handle, char *filename, int events, int status)
{
    caml_acquire_runtime_system();
    CAMLparam0();
    CAMLlocal2(callback, option);
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    if (filename == NULL)
        option = Val_int(0);
    else {
        option = caml_alloc_small(1, 0);
        Field(option, 0) = caml_copy_string(filename);
    }
    caml_callback3(
        callback, option, Val_int(events), Val_int(status));
    CAMLdrop;
    caml_release_runtime_system();
}

static void luv_fs_poll_trampoline(
    uv_fs_poll_t *c_handle, int status, uv_stat_t *prev, uv_stat_t *curr)
{
    caml_acquire_runtime_system();
    CAMLparam0();
    CAMLlocal1(callback);
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback3(
        callback, Val_int(status), caml_copy_nativeint((intnat)prev),
        caml_copy_nativeint((intnat)curr));
    CAMLdrop;
    caml_release_runtime_system();
}

static void luv_getaddrinfo_trampoline(
    uv_getaddrinfo_t *c_request, int status, struct addrinfo *res)
{
    caml_acquire_runtime_system();
    value callback;
    GET_REQUEST_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_int(status));
    caml_release_runtime_system();
}

static void luv_getnameinfo_trampoline(
    uv_getnameinfo_t *c_request, int status, const char *hostname,
    const char *service)
{
    caml_acquire_runtime_system();
    value callback;
    GET_REQUEST_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_int(status));
    caml_release_runtime_system();
}

static void luv_idle_trampoline(uv_idle_t *c_handle)
{
    caml_acquire_runtime_system();
    value callback;
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_unit);
    caml_release_runtime_system();
}

uv_key_t luv_once_callback_key;

static void luv_once_trampoline(void)
{
    value callback = (value)uv_key_get(&luv_once_callback_key);
    caml_callback(callback, Val_unit);
}

static void luv_poll_trampoline(uv_poll_t *c_handle, int status, int event)
{
    caml_acquire_runtime_system();
    value callback;
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback2(callback, Val_int(status), Val_int(event));
    caml_release_runtime_system();
}

static void luv_prepare_trampoline(uv_prepare_t *c_handle)
{
    caml_acquire_runtime_system();
    value callback;
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_unit);
    caml_release_runtime_system();
}

static void luv_random_trampoline(
    uv_random_t *c_request, int status, void *buffer, size_t length)
{
    caml_acquire_runtime_system();
    value callback;
    GET_REQUEST_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_int(status));
    caml_release_runtime_system();
}

static void luv_read_trampoline(
    uv_stream_t *c_handle, ssize_t nread, uv_buf_t *buffer)
{
    caml_acquire_runtime_system();
    value callback;
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_int((int)nread));
    caml_release_runtime_system();
}

static void luv_recv_trampoline(
    uv_udp_t *c_handle, ssize_t nread, uv_buf_t *buffer, struct sockaddr *addr,
    unsigned int flags)
{
    caml_acquire_runtime_system();
    CAMLparam0();
    CAMLlocal1(callback);
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback3(
        callback, Val_int((int)nread), caml_copy_nativeint((intnat)addr),
        Val_int(flags));
    CAMLdrop;
    caml_release_runtime_system();
}

static void luv_send_trampoline(uv_udp_send_t *c_request, int status)
{
    caml_acquire_runtime_system();
    value callback;
    GET_REQUEST_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_int(status));
    caml_release_runtime_system();
}

static void luv_shutdown_trampoline(uv_shutdown_t *c_request, int status)
{
    caml_acquire_runtime_system();
    value callback;
    GET_REQUEST_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_int(status));
    caml_release_runtime_system();
}

static void luv_signal_trampoline(uv_signal_t *c_handle, int signum)
{
    caml_acquire_runtime_system();
    value callback;
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_unit);
    caml_release_runtime_system();
}

static void luv_thread_trampoline(void *argument)
{
    // The argument to this trampoline is a GC root, which points to the OCaml
    // function to call in the new thread.

    caml_c_thread_register();
    caml_acquire_runtime_system();

    value *gc_root = (value*)argument;
    value callback = *gc_root;

    caml_remove_generational_global_root(gc_root);
    caml_stat_free(gc_root);

    caml_callback(callback, Val_unit);

    caml_release_runtime_system();
    caml_c_thread_unregister();
}

static void luv_timer_trampoline(uv_timer_t *c_handle)
{
    caml_acquire_runtime_system();
    value callback;
    GET_HANDLE_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_unit);
    caml_release_runtime_system();
}

static void luv_work_trampoline(uv_work_t *c_request)
{
    // caml_c_thread_register and caml_c_thread_unregister can both fail, but we
    // have no good way of reporting the failure, as we have no way of
    // communicating it back to OCaml code. Perhaps the data structures need to
    // be adjusted to permit this.

    caml_c_thread_register();
    caml_acquire_runtime_system();

    value callback;
    GET_REQUEST_CALLBACK(LUV_WORK_FUNCTION);
    caml_callback(callback, Val_unit);

    caml_release_runtime_system();
    caml_c_thread_unregister();
}

static void luv_write_trampoline(uv_write_t *c_request, int status)
{
    caml_acquire_runtime_system();
    value callback;
    GET_REQUEST_CALLBACK(LUV_GENERIC_CALLBACK);
    caml_callback(callback, Val_int(status));
    caml_release_runtime_system();
}

uv_after_work_cb luv_get_after_work_trampoline(void)
{
    return luv_after_work_trampoline;
}

uv_alloc_cb luv_get_alloc_trampoline(void)
{
    return luv_alloc_trampoline;
}

uv_async_cb luv_get_async_trampoline(void)
{
    return luv_async_trampoline;
}

uv_check_cb luv_get_check_trampoline(void)
{
    return luv_check_trampoline;
}

uv_close_cb luv_get_close_trampoline(void)
{
    return luv_close_trampoline;
}

uv_connect_cb luv_get_connect_trampoline(void)
{
    return luv_connect_trampoline;
}

uv_connection_cb luv_get_connection_trampoline(void)
{
    return luv_connection_trampoline;
}

uv_exit_cb luv_get_exit_trampoline(void)
{
    return luv_exit_trampoline;
}

uv_exit_cb luv_null_exit_trampoline(void)
{
    return NULL;
}

uv_fs_cb luv_get_fs_trampoline(void)
{
    return luv_fs_trampoline;
}

uv_fs_cb luv_null_fs_callback_pointer(void)
{
    return NULL;
}

luv_fs_event_cb luv_get_fs_event_trampoline(void)
{
    return luv_fs_event_trampoline;
}

luv_fs_poll_cb luv_get_fs_poll_trampoline(void)
{
    return luv_fs_poll_trampoline;
}

uv_getaddrinfo_cb luv_get_getaddrinfo_trampoline(void)
{
    return luv_getaddrinfo_trampoline;
}

uv_getnameinfo_cb luv_get_getnameinfo_trampoline(void)
{
    return luv_getnameinfo_trampoline;
}

uv_idle_cb luv_get_idle_trampoline(void)
{
    return luv_idle_trampoline;
}

luv_once_cb luv_get_once_trampoline(void)
{
    return luv_once_trampoline;
}

uv_poll_cb luv_get_poll_trampoline(void)
{
    return luv_poll_trampoline;
}

uv_prepare_cb luv_get_prepare_trampoline(void)
{
    return luv_prepare_trampoline;
}

uv_random_cb luv_get_random_trampoline(void)
{
    return luv_random_trampoline;
}

uv_random_cb luv_null_random_trampoline(void)
{
    return NULL;
}

luv_read_cb luv_get_read_trampoline(void)
{
    return luv_read_trampoline;
}

luv_udp_recv_cb luv_get_recv_trampoline(void)
{
    return luv_recv_trampoline;
}

uv_udp_send_cb luv_get_send_trampoline(void)
{
    return luv_send_trampoline;
}

uv_shutdown_cb luv_get_shutdown_trampoline(void)
{
    return luv_shutdown_trampoline;
}

uv_signal_cb luv_get_signal_trampoline(void)
{
    return luv_signal_trampoline;
}

uv_thread_cb luv_get_thread_trampoline(void)
{
    return luv_thread_trampoline;
}

uv_timer_cb luv_get_timer_trampoline(void)
{
    return luv_timer_trampoline;
}

uv_work_cb luv_get_work_trampoline(void)
{
    return luv_work_trampoline;
}

uv_write_cb luv_get_write_trampoline(void)
{
    return luv_write_trampoline;
}



// Modifiers for uv_queue_work requests when calling a C function.
enum {
    C_OCAML_GC_ROOT,
    C_FUNCTION,
    C_ARGUMENT,
    C_FIELD_COUNT
};

int luv_add_c_function_and_argument(
    uv_work_t *c_request, intnat function, intnat argument)
{
    void **c_fields = malloc(C_FIELD_COUNT * sizeof(void*));
    if (c_fields == NULL)
        return 0;

    c_fields[C_OCAML_GC_ROOT] = uv_req_get_data((uv_req_t*)c_request);
    c_fields[C_FUNCTION] = (void*)function;
    c_fields[C_ARGUMENT] = (void*)argument;

    uv_req_set_data((uv_req_t*)c_request, c_fields);

    return 1;
}

static void luv_after_c_work_trampoline(uv_work_t *c_request, int status)
{
    void **c_fields = uv_req_get_data((uv_req_t*)c_request);
    uv_req_set_data((uv_req_t*)c_request, c_fields[C_OCAML_GC_ROOT]);
    free(c_fields);

    luv_after_work_trampoline(c_request, status);
}

static void luv_c_work_trampoline(uv_work_t *c_request)
{
    void **c_fields = uv_req_get_data((uv_req_t*)c_request);
    void (*function)(void*) = c_fields[C_FUNCTION];
    void *argument = c_fields[C_ARGUMENT];
    function(argument);
}

uv_after_work_cb luv_get_after_c_work_trampoline(void)
{
    return luv_after_c_work_trampoline;
}

uv_work_cb luv_get_c_work_trampoline(void)
{
    return luv_c_work_trampoline;
}

int luv_thread_create_c(
    uv_thread_t *tid,
    const uv_thread_options_t* options,
    intnat entry,
    intnat arg)
{
    return uv_thread_create_ex(tid, options, (void*)entry, (void*)arg);
}

int luv_once_init(uv_once_t *guard)
{
    static int tls_key_initialized = 0;

    if (tls_key_initialized == 0) {
        int result = uv_key_create(&luv_once_callback_key);
        if (result != 0)
            return result;

        tls_key_initialized = 1;
    }

    static uv_once_t initial_state = UV_ONCE_INIT;
    memcpy(guard, &initial_state, sizeof(uv_once_t));

    return 0;
}

CAMLprim value luv_set_once_callback(value callback)
{
    uv_key_set(&luv_once_callback_key, (void*)callback);
    return Val_unit;
}





// Warning-suppressing wrappers.

char* luv_version_string(void)
{
    return (char*)uv_version_string();
}

char* luv_req_type_name(uv_req_type type)
{
    return (char*)uv_req_type_name(type);
}

char* luv_fs_get_path(const uv_fs_t *req)
{
    return (char*)uv_fs_get_path(req);
}

char* luv_dlerror(const uv_lib_t *lib)
{
    return (char*)uv_dlerror(lib);
}

int luv_fs_event_start(
    uv_fs_event_t *handle, luv_fs_event_cb cb, const char *path,
    unsigned int flags)
{
    return uv_fs_event_start(handle, (uv_fs_event_cb)cb, path, flags);
}

int luv_fs_poll_start(
    uv_fs_poll_t *handle, luv_fs_poll_cb poll_cb, const char *path,
    unsigned int interval)
{
    return uv_fs_poll_start(handle, (uv_fs_poll_cb)poll_cb, path, interval);
}

int luv_read_start(
    uv_stream_t *stream, uv_alloc_cb alloc_cb, luv_read_cb read_cb)
{
    return uv_read_start(stream, alloc_cb, (uv_read_cb)read_cb);
}

int luv_udp_recv_start(
    uv_udp_t *handle, uv_alloc_cb alloc_cb, luv_udp_recv_cb recv_cb)
{
    return uv_udp_recv_start(handle, alloc_cb, (uv_udp_recv_cb)recv_cb);
}

int luv_os_uname(char *buffer)
{
    return uv_os_uname((uv_utsname_t*)buffer);
}



// String conversion functions.

size_t luv_utf16_length_as_wtf8(const char *utf16, ssize_t utf16_len)
{
    return uv_utf16_length_as_wtf8((const uint16_t*)utf16, utf16_len);
}

int luv_utf16_to_wtf8(
    const char *utf16, ssize_t utf16_len, char **wtf8_ptr,
    size_t *wtf8_len_ptr)
{
    return
        uv_utf16_to_wtf8(
            (const uint16_t*)utf16, utf16_len, wtf8_ptr, wtf8_len_ptr);
}



// Other helpers.

char* luv_version_suffix(void)
{
    return UV_VERSION_SUFFIX;
}

int luv_spawn(
    uv_loop_t *loop,
    uv_process_t *handle,
    uv_exit_cb exit_cb,
    const char *file,
    char **args,
    int arg_count,
    char **env,
    int env_count,
    int set_env,
    const char *cwd,
    int do_cwd,
    int flags,
    int stdio_count,
    uv_stdio_container_t *stdio,
    int uid,
    int gid)
{
    args[arg_count] = NULL;

    if (set_env)
        env[env_count] = NULL;
    else
        env = NULL;

    if (do_cwd == 0)
        cwd = NULL;

    uv_process_options_t options;
    options.exit_cb = exit_cb;
    options.file = file;
    options.args = args;
    options.env = env;
    options.cwd = cwd;
    options.flags = flags;
    options.stdio_count = stdio_count;
    options.stdio = stdio;
    options.uid = uid;
    options.gid = gid;

    caml_release_runtime_system();
    int result = uv_spawn(loop, handle, &options);
    caml_acquire_runtime_system();

    return result;
}

// The libuv implementation requires contiguous storage for the strings
// accessible through argv, so we write the strings from the OCaml string array
// into such storage.
CAMLprim value luv_setup_args(value process_arguments)
{
    mlsize_t argc = caml_array_length(process_arguments);
    mlsize_t index;
    size_t pointer_table_size = (argc + 1) * sizeof(char*);

    size_t total_size = pointer_table_size;
    for (index = 0; index < argc; ++index)
        total_size += caml_string_length(Field(process_arguments, index)) + 1;

    char** argv = malloc(total_size);
    if (argv == NULL)
        return Val_false;

    char* strings_cursor = (char*)argv + pointer_table_size;
    for (index = 0; index < argc; ++index) {
        value argument = Field(process_arguments, index);

        size_t length = caml_string_length(argument);

        memcpy(strings_cursor, String_val(argument), length);
        strings_cursor[length] = '\0';

        argv[index] = strings_cursor;

        strings_cursor += length + 1;
    }
    argv[argc] = NULL;

    uv_setup_args((int)argc, argv);

    // We don't free argv because pointers into it are retained by libuv. This
    // function should be called at most once. If it is called multiple times,
    // this lack of free will lead to a memory leak. However, this may also
    // interact with uv_setup_args failing internally to allocate in libuv,
    // which condition is not reported by uv_setup_args up to luv_setup_args,
    // causing libuv to retain pointers into an older argv without us being able
    // to detect it. This is extremely improbable as it requires both
    // out-of-memory in libuv and the user violating the requirement to call
    // this only once, but, should it occur, we prefer a memory leak to pointers
    // into freed memory.

    return Val_true;
}

int luv_is_invalid_handle_value(uv_os_fd_t handle)
{
    if (handle == (uv_os_fd_t)-1)
        return 1;
    else
        return 0;
}

int luv_is_invalid_socket_value(uv_os_sock_t socket)
{
    if (socket == (uv_os_sock_t)-1)
        return 1;
    else
        return 0;
}

int luv_sa_family_to_int(sa_family_t family)
{
    return family;
}
