#include <webd/webd.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>

typedef struct {
  int foo;
} application_context;

webd_response* write_foo(webd_request* request, application_context* app) {
  kv_map* post = webd_request_post_params(request);
  json_object* json = webd_request_json_payload(request);
  const char* foo = NULL;
  if (post) {
    foo = kv_map_get(post, "foo");
  }
  if (!foo && json) {
    foo = json_object_get_string(json_object_object_get(json, "foo"));
  }
  if (!foo) {
    return webd_response_string(400, "'foo' parameter not set");
  } else {
    app->foo = atol(foo);
  }
  return webd_response_string(200, "OK");
}

webd_response* read_foo(webd_request* request, application_context* app) {
  return webd_response_json(200, json_object_new_int(app->foo));
}

bool kv_iterate(const char* key, const char* val) {
  fprintf(stderr, "%s: %s\n", key, val);
  return true;
}


webd_response* hello(webd_request* request, application_context* data) {
  kv_map* get = webd_request_get_params(request);
  if (get) {
    kv_map_iterate(get, (kv_map_iterate_callback)kv_iterate, NULL);
  }
  fprintf(stderr, "path: %s\n", webd_request_path(request));
  return webd_response_string(200, "Hello World");
}

webd_response* hello2(webd_request* request, application_context* data) {
  return webd_response_string(200, "Hello World2");
}

#define APP_ROUTE(func) (webd_endpoint_handler_func)(func)

int main() {
  application_context app = {
    .foo = 123
  };
  webd_server_daemon* daemon = webd_server_daemon_create(
      (webd_server_daemon_parameters) {
        .endpoints = (webd_endpoint[]){
          {"/hi", REST_HTTP_POST, APP_ROUTE(hello), &app},
          {"/hi/ho", REST_HTTP_POST, APP_ROUTE(hello2), &app},
          {"/read_foo", REST_HTTP_POST, APP_ROUTE(read_foo), &app},
          {"/write_foo", REST_HTTP_POST, APP_ROUTE(write_foo), &app},
          REST_ENDPOINTS_END
        },
        .num_worker_threads = 32,
        .socket_path = ":9000"
      });
  webd_server_daemon_start(daemon);
  pause();
  webd_server_daemon_delete(daemon);
  return 0;
}
