#pragma once

#include "types.h"

// -- Definitions ---------------------
#ifdef _WIN32
DWORD WINAPI _webui_run_browser_task(LPVOID _arg);
int _webui_system_win32(_webui_window_t* win, char* cmd, bool show);
int _webui_system_win32_out(const char* cmd, char ** output, bool show);
bool _webui_socket_test_listen_win32(size_t port_num);
bool _webui_get_windows_reg_value(HKEY key, LPCWSTR reg, LPCWSTR value_name, char value[WEBUI_MAX_PATH]);
bool _webui_str_to_wide(const char *s, wchar_t **w);
#define WEBUI_THREAD_SERVER_START DWORD WINAPI _webui_server_thread(LPVOID arg)
#define WEBUI_THREAD_RECEIVE DWORD WINAPI _webui_ws_process_thread(LPVOID _arg)
#define WEBUI_THREAD_WEBVIEW DWORD WINAPI _webui_webview_thread(LPVOID arg)
#define WEBUI_THREAD_MONITOR DWORD WINAPI _webui_folder_monitor_thread(LPVOID arg)
#define WEBUI_THREAD_RETURN return 0;
#else
void * _webui_run_browser_task(void * _arg);
#define WEBUI_THREAD_SERVER_START void * _webui_server_thread(void * arg)
#define WEBUI_THREAD_RECEIVE void * _webui_ws_process_thread(void * _arg)
#define WEBUI_THREAD_WEBVIEW void * _webui_webview_thread(void * arg)
#define WEBUI_THREAD_MONITOR void * _webui_folder_monitor_thread(void * arg)
#define WEBUI_THREAD_RETURN pthread_exit(NULL);
#endif
void _webui_init(void);
bool _webui_show(_webui_window_t* win, struct mg_connection* client, const char* content, size_t browser);
bool _webui_get_cb_index(_webui_window_t* win, const char* element, size_t* id);
size_t _webui_get_free_port(void); 
void _webui_free_port(size_t port);
char* _webui_get_current_path(void);
void _webui_send_client_ws(_webui_window_t* win, struct mg_connection* client,
    size_t connection_id, char* packet, size_t packets_size);
void _webui_window_event(
    _webui_window_t* win, size_t connection_id, int event_type, char* element, size_t event_number,
    size_t client_id, const char* cookies
);
int _webui_cmd_sync(_webui_window_t* win, char* cmd, bool show);
int _webui_cmd_async(_webui_window_t* win, char* cmd, bool show);
int _webui_run_browser(_webui_window_t* win, char* cmd);
void _webui_clean(void);
bool _webui_browser_exist(_webui_window_t* win, size_t browser);
const char* _webui_get_temp_path();
bool _webui_folder_exist(const char* folder);
void _webui_delete_folder(char* folder);
bool _webui_browser_create_new_profile(_webui_window_t* win, size_t browser);
bool _webui_browser_start_chrome(_webui_window_t* win, const char* address);
bool _webui_browser_start_edge(_webui_window_t* win, const char* address);
bool _webui_browser_start_epic(_webui_window_t* win, const char* address);
bool _webui_browser_start_vivaldi(_webui_window_t* win, const char* address);
bool _webui_browser_start_brave(_webui_window_t* win, const char* address);
bool _webui_browser_start_firefox(_webui_window_t* win, const char* address);
bool _webui_browser_start_yandex(_webui_window_t* win, const char* address);
bool _webui_browser_start_chromium(_webui_window_t* win, const char* address);
bool _webui_browser_start(_webui_window_t* win, const char* address, size_t _browser);
long _webui_timer_diff(struct timespec * start, struct timespec* end);
void _webui_timer_start(_webui_timer_t* t);
bool _webui_timer_is_end(_webui_timer_t* t, size_t ms);
void _webui_timer_clock_gettime(struct timespec * spec);
bool _webui_set_root_folder(_webui_window_t* win, const char* path);
const char* _webui_generate_js_bridge(_webui_window_t* win, struct mg_connection* client);
void _webui_free_mem(void * ptr);
bool _webui_file_exist_mg(_webui_window_t* win, struct mg_connection* client);
bool _webui_file_exist(const char* path);
void _webui_free_all_mem(void);
bool _webui_show_window(_webui_window_t* win, struct mg_connection* client,
    const char* content, int type, size_t browser);
bool _webui_is_empty(const char* s);
size_t _webui_strlen(const char* s);
uint16_t _webui_get_run_id(void);
void * _webui_malloc(size_t size);
void _webui_sleep(long unsigned int ms);
size_t _webui_find_the_best_browser(_webui_window_t* win);
bool _webui_is_process_running(const char* process_name);
void _webui_panic(char* msg);
void _webui_kill_pid(size_t pid);
_webui_window_t* _webui_dereference_win_ptr(void * ptr);
int _webui_get_browser_args(_webui_window_t* win, size_t browser, char* buffer, size_t len);
void _webui_mutex_init(webui_mutex_t* mutex);
void _webui_mutex_lock(webui_mutex_t* mutex);
void _webui_mutex_unlock(webui_mutex_t* mutex);
void _webui_mutex_destroy(webui_mutex_t* mutex);
bool _webui_mutex_is_connected(_webui_window_t* win, int update);
bool _webui_mutex_app_is_exit_now(int update);
bool _webui_mutex_win_is_exit_now(_webui_window_t* win, int update);
bool _webui_mutex_is_webview_update(_webui_window_t* win, int update);
void _webui_condition_init(webui_condition_t* cond);
void _webui_condition_wait(webui_condition_t* cond, webui_mutex_t* mutex);
void _webui_condition_signal(webui_condition_t* cond);
void _webui_condition_destroy(webui_condition_t* cond);
void _webui_http_send(_webui_window_t* win, struct mg_connection* client,
    const char* mime_type, const char* body, size_t body_len, bool cache);
void _webui_http_send_file(_webui_window_t* win, struct mg_connection* client,
    const char* mime_type, const char* path, bool cache);
void _webui_http_send_header(_webui_window_t* win, struct mg_connection* client,
    const char* mime_type, size_t body_len, bool cache);
void _webui_http_send_error(struct mg_connection* client, const char* body, int status);
int _webui_http_handler(struct mg_connection* client, void * _win);
int _webui_ws_connect_handler(const struct mg_connection* client, void * _win);
void _webui_ws_ready_handler(struct mg_connection* client, void * _win);
int _webui_ws_data_handler(struct mg_connection* client, int opcode, char* data, size_t datasize, void * _win);
void _webui_ws_close_handler(const struct mg_connection* client, void * _win);
void _webui_receive(_webui_window_t* win, struct mg_connection* client, int event_type, void * data, size_t len);
void _webui_ws_process(_webui_window_t* win, struct mg_connection* client, size_t connection_id, 
    void* ptr, size_t len, size_t recvNum, int event_type);
bool _webui_connection_save(_webui_window_t* win, struct mg_connection* client, size_t* connection_id);
bool _webui_connection_get_id(_webui_window_t* win, struct mg_connection* client, size_t* connection_id);
void _webui_connection_remove(_webui_window_t* win, struct mg_connection* client);
void _webui_remove_firefox_profile_ini(const char* path, const char* profile_name);
bool _webui_is_firefox_ini_profile_exist(const char* path, const char* profile_name);
void _webui_send_client(_webui_window_t* win, struct mg_connection *client, 
    uint16_t id, unsigned char cmd, const char* data, size_t len, bool token_bypass);
void _webui_send_all(_webui_window_t* win, uint16_t id, unsigned char cmd, const char* data, size_t len);
uint16_t _webui_get_id(const char* data);
uint32_t _webui_get_token(const char* data);
uint32_t _webui_generate_random_uint32();
const char* _webui_url_encode(const char* str);
bool _webui_open_url_native(const char* url);
bool _webui_is_valid_url(const char* url);
bool _webui_port_is_used(size_t port_num);
char* _webui_str_dup(const char* src);
void _webui_bridge_api_handler(webui_event_t* e);
// size_t _webui_hash_djb2(const char* s);
size_t _webui_new_event_inf(_webui_window_t* win, webui_event_inf_t** event_inf);
void _webui_free_event_inf(_webui_window_t* win, size_t event_num);
const char* _webui_get_cookies_full(const struct mg_connection* client);
void _webui_get_cookies(const struct mg_connection* client, char* buffer);
bool _webui_client_cookies_save(_webui_window_t* win, const char* cookies, size_t* client_id);
bool _webui_client_cookies_get_id(_webui_window_t* win, const char* cookies, size_t* client_id);
// void _webui_client_cookies_free_all(_webui_window_t* win);
// void _webui_client_cookies_free(_webui_window_t* win, struct mg_connection* client);
size_t _webui_client_get_id(_webui_window_t* win, struct mg_connection* client);
void _webui_generate_cookies(char* cookies, size_t length);
int _webui_serve_file(_webui_window_t* win, struct mg_connection* client, size_t client_id);
int _webui_external_file_handler(_webui_window_t* win, struct mg_connection* client, size_t client_id);
int _webui_interpret_file(_webui_window_t* win, struct mg_connection* client, char* index, size_t client_id);
void _webui_webview_update(_webui_window_t* win);
const char* _webui_get_local_ip(void);
size_t _webui_get_child_process_id(_webui_window_t* win);
// WebView
#ifdef _WIN32
// Microsoft Windows
void _webui_wv_free(_webui_wv_win32_t* webView);
void _webui_wv_close(_webui_wv_win32_t *webView);
bool _webui_wv_navigate(_webui_wv_win32_t* webView, wchar_t* url);
bool _webui_wv_set_position(_webui_wv_win32_t* webView, int x, int y);
bool _webui_wv_set_size(_webui_wv_win32_t* webView, int windowWidth, int windowHeight);
bool _webui_wv_show(_webui_window_t* win, char* url);
void _webui_wv_event_closed(_webui_window_t* win);
bool _webui_wv_maximize(_webui_wv_win32_t* webView);
bool _webui_wv_minimize(_webui_wv_win32_t* webView);
#elif __linux__
// Linux
void _webui_wv_free();
void _webui_wv_close(_webui_wv_linux_t *webView);
bool _webui_wv_navigate(_webui_wv_linux_t* webView, char* url);
bool _webui_wv_set_position(_webui_wv_linux_t* webView, int x, int y);
bool _webui_wv_set_size(_webui_wv_linux_t* webView, int windowWidth, int windowHeight);
bool _webui_wv_show(_webui_window_t* win, char* url);
void _webui_wv_event_closed(void *widget, void *arg);
int _webui_wv_exit_schedule(void* arg);
bool _webui_wv_maximize(_webui_wv_linux_t* webView);
bool _webui_wv_minimize(_webui_wv_linux_t* webView);
bool _webui_load_gtk_and_webkit();
#else
// macOS
void _webui_wv_free(_webui_wv_macos_t* webView);
void _webui_wv_close(_webui_wv_macos_t *webView);
bool _webui_wv_navigate(_webui_wv_macos_t* webView, char* url);
bool _webui_wv_set_position(_webui_wv_macos_t* webView, int x, int y);
bool _webui_wv_set_size(_webui_wv_macos_t* webView, int windowWidth, int windowHeight);
bool _webui_wv_show(_webui_window_t* win, char* url);
void _webui_wv_event_closed(int index);
bool _webui_wv_maximize(_webui_wv_macos_t* webView);
bool _webui_wv_minimize(_webui_wv_macos_t* webView);
#endif

#ifdef WEBUI_TLS
int _webui_tls_initialization(void * ssl_ctx, void * ptr);
bool _webui_tls_generate_self_signed_cert(char* root_cert, char* root_key, char* ssl_cert, char* ssl_key);
bool _webui_check_certificate(const char* certificate_pem, const char* private_key_pem);
#endif
#ifdef WEBUI_LOG
void _webui_print_hex(const char* data, size_t len);
void _webui_print_ascii(const char* data, size_t len);
int _webui_http_log(const struct mg_connection* client, const char* message);
#endif
WEBUI_THREAD_SERVER_START;
WEBUI_THREAD_RECEIVE;
WEBUI_THREAD_WEBVIEW;
WEBUI_THREAD_MONITOR;

// Safe C STD
#ifdef _WIN32
#define WEBUI_STR_TOK(str, delim, context) strtok_s(str, delim, context)
#define WEBUI_FILE_OPEN(file, filename, mode) fopen_s(&file, filename, mode)
#define WEBUI_SN_PRINTF_DYN(buffer, buffer_size, format, ...) snprintf(buffer, (buffer_size + 1), format, ##__VA_ARGS__)
#define WEBUI_SN_PRINTF_STATIC(buffer, buffer_size, format, ...) snprintf(buffer, buffer_size, format, ##__VA_ARGS__)
#define WEBUI_STR_COPY_DYN(dest, dest_size, src) strcpy_s(dest, (dest_size + 1), src)
#define WEBUI_STR_COPY_STATIC(dest, dest_size, src) strcpy_s(dest, dest_size, src)
#define WEBUI_STR_CAT_DYN(dest, dest_size, src) strcat_s(dest, (dest_size + 1), src)
#define WEBUI_STR_CAT_STATIC(dest, dest_size, src) strcat_s(dest, (dest_size), src)
#else
#define WEBUI_STR_TOK(str, delim, context) strtok_r(str, delim, context)
#define WEBUI_FILE_OPEN(file, filename, mode) ((file) = fopen(filename, mode))
#define WEBUI_SN_PRINTF_DYN(buffer, buffer_size, format, ...) snprintf(buffer, (buffer_size + 1), format, ##__VA_ARGS__)
#define WEBUI_SN_PRINTF_STATIC(buffer, buffer_size, format, ...) snprintf(buffer, buffer_size, format, ##__VA_ARGS__)
#define WEBUI_STR_COPY_DYN(dest, dest_size, src) strncpy(dest, src, (dest_size + 1))
#define WEBUI_STR_COPY_STATIC(dest, dest_size, src) strncpy(dest, src, dest_size)
#define WEBUI_STR_CAT_DYN(dest, dest_size, src) strncat(dest, src, (dest_size + 1))
#define WEBUI_STR_CAT_STATIC(dest, dest_size, src) strncat(dest, src, (dest_size - (strlen(dest) - 1)))
#endif

// Assert
#define WEBUI_ASSERT(s) _webui_panic(s);assert(0 && s);

// -- Interface's Functions ----------------
void _webui_interface_bind_handler_all(webui_event_t* e);
void _webui_interface_bind_handler(webui_event_t* e);
