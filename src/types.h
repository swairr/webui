#pragma once

// 64Mb max dynamic memory allocation
#define WEBUI_MAX_BUF (64000000)

// -- Includes ------------------------
#include "webui.h"                  // WebUI Header

// -- WebView -------------------------
#ifdef _WIN32
    #include "webview/WebView2.h"
#elif __linux__
    #include <dlfcn.h>
#else
    // ...
#endif

// -- Third-party ---------------------
#ifdef WEBUI_TLS
    #ifdef _WIN32
        #ifndef WIN32_LEAN_AND_MEAN
            #define WIN32_LEAN_AND_MEAN
        #endif
    #endif
    // OpenSSL
    #include <openssl/bio.h>
    #include <openssl/evp.h>
    #include <openssl/pem.h>
    #include <openssl/rsa.h>
    #include <openssl/ssl.h>
    #include <openssl/x509.h>
    #ifdef WEBUI_LOG
        #include <openssl/err.h>
    #endif
#endif
#define MG_BUF_LEN (WEBUI_MAX_BUF)
#include "civetweb/civetweb.h"

// -- Disable Non-critical warnings ---
#ifdef _MSC_VER
    #pragma warning(push, 0)
    // Disable spectre warnings
    #pragma warning(disable: 5045)
#elif defined(__clang__)
    // ...
#elif defined(__GNUC__)
    // ...
#endif

// -- Defines -------------------------
#define WEBUI_SIGNATURE      0xDD    // All packets should start with this 8bit
#define WEBUI_CMD_JS         0xFE    // Command: JavaScript result in frontend
#define WEBUI_CMD_JS_QUICK   0xFD    // Command: JavaScript result in frontend
#define WEBUI_CMD_CLICK      0xFC    // Command: Click event
#define WEBUI_CMD_NAVIGATION 0xFB    // Command: Frontend navigation
#define WEBUI_CMD_CLOSE      0xFA    // Command: Close window
#define WEBUI_CMD_CALL_FUNC  0xF9    // Command: Backend function call
#define WEBUI_CMD_SEND_RAW   0xF8    // Command: Send raw binary data to the UI
#define WEBUI_CMD_ADD_ID     0xF7    // Command: Add new bind ID
#define WEBUI_CMD_MULTI      0xF6    // Command: Multi packet data
#define WEBUI_CMD_CHECK_TK   0xF5    // Command: Check validity of a client's token
#define WEBUI_CMD_WIN_DRAG   0xF4    // Command: Drag window (WebUI `-webkit-app-region: drag;` custom implementation)
#define WEBUI_CMD_WIN_RESIZED 0xF3   // Command: Update window coordinates for WebUI `-webkit-app-region: drag;` custom implementation
#define WEBUI_PROTOCOL_SIZE  (8)     // Protocol header size in bytes
#define WEBUI_PROTOCOL_SIGN  (0)     // Protocol byte position: Signature (1 Byte)
#define WEBUI_PROTOCOL_TOKEN (1)     // Protocol byte position: Token (4 Bytes)
#define WEBUI_PROTOCOL_ID    (5)     // Protocol byte position: ID (2 Bytes)
#define WEBUI_PROTOCOL_CMD   (7)     // Protocol byte position: Command (1 Byte)
#define WEBUI_PROTOCOL_DATA  (8)     // Protocol byte position: Data (n Byte)
#define WEBUI_MUTEX_GET_STATUS  (0)  // Check boolen mutex without update
#define WEBUI_MUTEX_SET_TRUE    (1)  // Update boolen mutex to true
#define WEBUI_MUTEX_SET_FALSE   (2)  // Update boolen mutex false
#define WEBUI_WS_DATA        (1)     // Internal WS Event (Data received)
#define WEBUI_WS_OPEN        (2)     // Internal WS Event (New connection)
#define WEBUI_WS_CLOSE       (3)     // Internal WS Event (Connection close)
#define WEBUI_SHOW_HTML      (1)     // Show window using HTML
#define WEBUI_SHOW_FILE      (2)     // Show window using a local file
#define WEBUI_SHOW_URL       (3)     // Show window using a URL
#define WEBUI_SHOW_FOLDER    (4)     // Show window using a Folder
#define WEBUI_MIN_PORT       (10000) // Minimum socket port
#define WEBUI_MAX_PORT       (65500) // Should be less than 65535
#define WEBUI_STDOUT_BUF     (10240) // Command STDOUT output buffer size
#define WEBUI_DEFAULT_PATH   "."     // Default root path
#define WEBUI_DEF_TIMEOUT    (15)    // Default startup timeout in seconds
#define WEBUI_RELOAD_TIMEOUT (1500)  // Default reload page timeout in milliseconds
#define WEBUI_MAX_TIMEOUT    (60)    // Maximum startup timeout in seconds the user can set
#define WEBUI_MIN_WIDTH      (100)   // Minimal window width
#define WEBUI_MIN_HEIGHT     (100)   // Minimal window height
#define WEBUI_DEF_WIDTH      (800)   // Default window width
#define WEBUI_DEF_HEIGHT     (600)   // Default window height
#define WEBUI_MAX_WIDTH      (3840)  // Maximal window width (4K Monitor)
#define WEBUI_MAX_HEIGHT     (2160)  // Maximal window height (4K Monitor)
#define WEBUI_MIN_X          (0)     // Minimal window X
#define WEBUI_MIN_Y          (0)     // Minimal window Y
#define WEBUI_MAX_X          (3000)  // Maximal window X (4K Monitor)
#define WEBUI_MAX_Y          (1800)  // Maximal window Y (4K Monitor)
#define WEBUI_PROFILE_NAME   "WebUI" // Default browser profile name (Used only for Firefox)
#define WEBUI_COOKIES_LEN    (32)    // Authentification cookies len
#define WEBUI_COOKIES_BUF    (64)    // Authentification cookies buffer size
#define WEBUI_NATIVE_BROWSER (99)    // Internal ID used to avoid terminating the user's native browser on exit
#define WEBUI_SYS_CMD_TIMEOUT (1500) // Max time to wait for a system command to run

#ifdef WEBUI_TLS
#define WEBUI_SECURE         "TLS-Encryption"
#define WEBUI_SSL_SIZE       (4096)         // SSL Max PEM Size
#define WEBUI_SSL_EXPIRE     (72 * 60 * 60) // SSL Expires (Integer)
#define WEBUI_SSL_EXPIRE_STR "259201"       // SSL Expires (String)
#define WEBUI_HTTP_PROTOCOL  "https://"
#define WEBUI_WS_PROTOCOL    "wss://"
#else
#define WEBUI_SECURE        "Non-Encrypted"
#define WEBUI_HTTP_PROTOCOL "http://"
#define WEBUI_WS_PROTOCOL   "ws://"
#endif

#ifdef WEBUI_DYNAMIC
#define WEBUI_LIB_TYPE "Dynamic"
#else
#define WEBUI_LIB_TYPE "Static"
#endif

#ifdef _WIN32
#define WEBUI_OS "Microsoft Windows"
#elif __APPLE__
#define WEBUI_OS "Apple macOS"
#else
#define WEBUI_OS "GNU/Linux"
#endif

// Mutex
#ifdef _WIN32
typedef CRITICAL_SECTION webui_mutex_t;
typedef CONDITION_VARIABLE webui_condition_t;
#else
typedef pthread_mutex_t webui_mutex_t;
typedef pthread_cond_t webui_condition_t;
#endif

// Compiler
#if defined(_MSC_VER)
    #define WEBUI_COMPILER "MSVC"
#elif defined(__GNUC__) && !defined(__clang__)
    #define WEBUI_COMPILER "GCC"
#elif defined(__clang__)
    #define WEBUI_COMPILER "Clang"
#else
    #define WEBUI_COMPILER "Unknown"
#endif

// Verbose Log
#ifdef WEBUI_LOG
    #define WEBUI_LOG_VERBOSE
#endif

// Timer
typedef struct _webui_timer_t {
    struct timespec start;
    struct timespec now;
} _webui_timer_t;

// Event data
typedef struct webui_event_inf_t {
    // Client
    struct mg_connection* client;
    size_t connection_id;
    // Args and Response
    char* event_data[WEBUI_MAX_ARG + 1]; // Event data (string | num | bool | raw)
    size_t event_size[WEBUI_MAX_ARG + 1]; // Event data size (in bytes)
    char* response; // Event response (string)
    size_t count; // Event arguments count
    bool done;
} webui_event_inf_t;

// WebView
#ifdef _WIN32
    typedef struct _webui_wv_win32_t {
        // Win32 WebView
        ICoreWebView2Environment* webviewEnvironment;
        ICoreWebView2Controller* webviewController;
        ICoreWebView2* webviewWindow;
        HWND hwnd;
        void* titleChangedHandler;
        void* titleChangedHandler_lpVtbl;
        void* createWebViewEnvironmentHandler;
        void* createWebViewEnvironmentHandler_lpVtbl;
        void* createWebViewControllerHandler;
        void* createWebViewControllerHandler_lpVtbl;
        // WebUI Window
        wchar_t* url;
        bool navigate;
        bool size;
        bool position;
        int width;
        int height;
        int x;
        int y;
        bool stop;
    } _webui_wv_win32_t;
#elif __linux__
    void* libgtk;
    void* libwebkit;
    // GTK Symbol Definition
    typedef void *(*gtk_init_func)(int *argc, char ***argv); // Ini
    typedef void (*gtk_widget_show_all_func)(void *); // Show
    typedef int (*gtk_main_iteration_do_func)(int); // Last UI draw when exit
    typedef int (*gtk_events_pending_func)(void); // Last UI draw when exit
    typedef void *(*gtk_main_func)(void); // Main loop
    typedef void *(*gtk_main_quit_func)(void); // Exit main loop
    typedef int (*g_timeout_add_func)(int, int (*function)(void*), void*); // WebUI exit loop
    typedef void (*gtk_container_add_func)(void *, void *); // WebView Container
    typedef void *(*gtk_window_new_func)(int); // New Window
    typedef int (*g_idle_add_func)(int (*function)(void*), void*); // New Window creation schedule    
    typedef void (*gtk_window_set_default_size_func)(void *, int, int);
    typedef void (*gtk_window_set_title_func)(void *, const char *);
    typedef void (*gtk_window_move_func)(void *, int, int);
    typedef void (*gtk_window_close_func)(void *);
    typedef void *(*gdk_display_get_default_func)(void);
    typedef void *(*gdk_display_get_primary_monitor_func)(void *);
    typedef void (*gdk_monitor_get_geometry_func)(void *, void *);
    typedef void (*gtk_window_resize_func)(void *, int, int);
    typedef void (*gtk_window_set_decorated_func)(void *, int);
    typedef void (*gtk_window_set_resizable_func)(void *, int);
    typedef void (*gtk_window_set_position_func)(void *, int);
    typedef unsigned long (*g_signal_connect_data_func)(void *, const char *, void (*callback)(void), void *, void *, int);
    // GTK Symbol Initialization
    gtk_init_func gtk_init = NULL;
    gtk_widget_show_all_func gtk_widget_show_all = NULL;
    gtk_main_iteration_do_func gtk_main_iteration_do = NULL;
    gtk_main_func gtk_main = NULL;
    gtk_main_quit_func gtk_main_quit = NULL;
    g_timeout_add_func g_timeout_add = NULL;
    gtk_events_pending_func gtk_events_pending = NULL;
    gtk_container_add_func gtk_container_add = NULL;
    gtk_window_new_func gtk_window_new = NULL;
    gtk_window_set_default_size_func gtk_window_set_default_size = NULL;
    gtk_window_set_title_func gtk_window_set_title = NULL;
    gtk_window_move_func gtk_window_move = NULL;
    gtk_window_close_func gtk_window_close = NULL;
    gdk_display_get_default_func gdk_display_get_default = NULL;
    gdk_display_get_primary_monitor_func gdk_display_get_primary_monitor = NULL;
    gdk_monitor_get_geometry_func gdk_monitor_get_geometry = NULL;
    gtk_window_resize_func gtk_window_resize = NULL;
    gtk_window_set_decorated_func gtk_window_set_decorated = NULL;
    gtk_window_set_resizable_func gtk_window_set_resizable = NULL;
    gtk_window_set_position_func gtk_window_set_position = NULL;
    g_signal_connect_data_func g_signal_connect_data = NULL;
    g_idle_add_func g_idle_add = NULL;
    // GTK Structs
    typedef struct {
        int x;
        int y;
        int width;
        int height;
    } GdkRectangle;
    // WebKit Symbol Addresses
    typedef void *(*webkit_web_view_new_func)(void);
    typedef void (*webkit_web_view_load_uri_func)(void *, const char *);
    typedef const char *(*webkit_web_view_get_title_func)(void *);
    webkit_web_view_new_func webkit_web_view_new = NULL;
    webkit_web_view_load_uri_func webkit_web_view_load_uri = NULL;
    webkit_web_view_get_title_func webkit_web_view_get_title = NULL;
    
    typedef struct _webui_wv_linux_t {
        // Linux WebView
        void* gtk_win;
        void* gtk_wv;
        bool open;
        // WebUI Window
        char* url;
        bool navigate;
        bool size;
        bool position;
        unsigned int width;
        unsigned int height;
        unsigned int x;
        unsigned int y;
        bool stop;
    } _webui_wv_linux_t;
#else
    extern bool _webui_macos_wv_new(int index, bool frameless, bool resizable);
    extern void _webui_macos_wv_new_thread_safe(int index, bool frameless, bool resizable);
    extern bool _webui_macos_wv_show(int index, const char* urlString, int x, int y, int width, int height);
    extern bool _webui_macos_wv_close(int index);
    extern bool _webui_macos_wv_set_position(int index, int x, int y);
    extern bool _webui_macos_wv_set_size(int index, int width, int height);
    extern bool _webui_macos_wv_navigate(int index, const char* urlString);
    extern void _webui_macos_wv_process();
    extern void _webui_macos_wv_stop();
    extern void _webui_macos_wv_set_close_cb(void (*cb)(int index));
    extern void _webui_macos_wv_start();
    extern bool _webui_macos_wv_maximize(int index);
    extern bool _webui_macos_wv_minimize(int index);

    typedef struct _webui_wv_macos_t {
        // macOS WebView
        int index;
        // WebUI Window
        char* url;
        bool navigate;
        bool size;
        bool position;
        unsigned int width;
        unsigned int height;
        unsigned int x;
        unsigned int y;
        bool stop;
    } _webui_wv_macos_t;
#endif

// Window
typedef struct _webui_window_t {
    // Client
    size_t clients_count;
    struct mg_connection* single_client; // Single client
    bool single_client_token_check;
    // Server
    bool wait; // Let server thread wait more time for websocket
    bool server_running; // Slow check
    bool connected; // Fast check
    size_t server_port;
    char* url;
    char* public_url;
    const char* html;
    char* server_root_path;
    #ifdef _WIN32
    HANDLE server_thread;
    #else
    pthread_t server_thread;
    #endif
    // Window
    uint32_t token;
    size_t num; // Window number
    const char* html_elements[WEBUI_MAX_IDS];
    bool has_all_events;
    void* cb_context[WEBUI_MAX_IDS];
    void(*cb[WEBUI_MAX_IDS])(webui_event_t* e);
    void(*cb_interface[WEBUI_MAX_IDS])(size_t, size_t, char* , size_t, size_t);
    bool ws_block;
    bool is_embedded_html;
    bool is_closed;
    size_t custom_server_port;
    const char* icon;
    const char* icon_type;
    size_t current_browser;
    char* browser_path;
    bool custom_profile;
    bool default_profile;
    char* profile_path;
    char* profile_name;
    char* custom_parameters;
    size_t runtime;
    bool kiosk_mode;
    bool disable_browser_high_contrast;
    bool resizable;
    bool frameless;
    bool transparent;
    bool hide;
    int width;
    int height;
    bool size_set;
    int minimum_width;
    int minimum_height;
    bool minimum_size_set;
    int x;
    int y;
    bool position_set;
    const void*(*files_handler)(const char* filename, int* length);
    const void*(*files_handler_window)(size_t window, const char* filename, int* length);
    const void* file_handler_async_response;
    int file_handler_async_len;
    bool file_handler_async_done;
    webui_event_inf_t* events[WEBUI_MAX_IDS];
    size_t events_count;
    bool is_public;
    bool proxy_set;
    char *proxy_server;
    webui_mutex_t mutex_win_exit_now;
    bool win_exit_now;
    // WebView
    bool allow_webview;
    bool allow_browser;
    bool update_webview;
    webui_mutex_t mutex_webview_update;
    webui_condition_t condition_webview_update;
    #ifdef _WIN32
    _webui_wv_win32_t* webView;
    #elif __linux__
    _webui_wv_linux_t* webView;
    #else
    _webui_wv_macos_t* webView;
    #endif
}
_webui_window_t;

// Core
typedef struct _webui_core_t {
    struct {
        bool show_wait_connection;
        bool show_auto_js_inject;
        bool ws_block;
        bool folder_monitor;
        bool multi_client;
        bool use_cookies;
        bool asynchronous_response;
    } config;
    struct mg_connection* clients[WEBUI_MAX_IDS];
    size_t clients_win_num[WEBUI_MAX_IDS];
    bool clients_token_check[WEBUI_MAX_IDS];
    char* cookies[WEBUI_MAX_IDS];
    bool cookies_single_set[WEBUI_MAX_IDS];
    size_t servers;
    size_t used_ports[WEBUI_MAX_IDS];
    size_t startup_timeout;
    size_t cb_count;
    bool app_exit_now;
    bool run_done[WEBUI_MAX_IDS]; // 2 Bytes ID
    char* run_userBuffer[WEBUI_MAX_IDS];
    size_t run_userBufferLen[WEBUI_MAX_IDS];
    bool run_error[WEBUI_MAX_IDS];
    uint16_t run_last_id;
    bool initialized;
    char* executable_path;
    void * ptr_list[WEBUI_MAX_IDS * 2];
    size_t ptr_last_pos;
    size_t ptr_size[WEBUI_MAX_IDS * 2];
    size_t current_browser;
    _webui_window_t* wins[WEBUI_MAX_IDS];
    bool wins_reserved[WEBUI_MAX_IDS];
    webui_mutex_t mutex_server_start;
    webui_mutex_t mutex_send;
    webui_mutex_t mutex_receive;
    webui_mutex_t mutex_wait;
    webui_mutex_t mutex_bridge;
    webui_mutex_t mutex_js_run;
    webui_mutex_t mutex_win_connect;
    webui_mutex_t mutex_app_exit_now;
    webui_mutex_t mutex_http_handler;
    webui_mutex_t mutex_client;
    webui_mutex_t mutex_async_response;
    webui_mutex_t mutex_mem;
    webui_mutex_t mutex_token;
    webui_condition_t condition_wait;
    char* default_server_root_path;
    bool ui;
    char* custom_browser_folder_path;
    #ifdef WEBUI_TLS
    char* root_cert;
    char* root_key;
    char* ssl_cert;
    char* ssl_key;
    #endif
    // WebView
    bool is_browser_main_run;
    bool is_webview;
    #ifdef _WIN32
    char* webview_cacheFolder;
    HMODULE webviewLib;
    #elif __linux__
    bool is_gtk_main_run;
    #else
    bool is_wkwebview_main_run;
    #endif
}
_webui_core_t;
extern _webui_core_t _webui;

typedef struct _webui_recv_arg_t {
    _webui_window_t* win;
    void * ptr;
    size_t len;
    size_t recvNum;
    int event_type;
    struct mg_connection* client;
    size_t connection_id;
}
_webui_recv_arg_t;
