/*
  WebUI Library
  https://webui.me
  https://github.com/webui-dev/webui
  Copyright (c) 2020-2025 Hassan Draga.
  Licensed under MIT License.
  All rights reserved.
  Canada.
*/

#include "types.h"
#include "internal.h"

// -- Heap ----------------------------
static _webui_core_t _webui;

// -- Functions -----------------------
void webui_run_client(webui_event_t* e, const char* script) {

    #ifdef WEBUI_LOG
    printf("[User] webui_run_client([%zu])\n", e->window);
    printf("[User] webui_run_client([%zu]) -> Script: [%s]\n", e->window, script);
    #endif

    // Initialization
    _webui_init();

    size_t js_len = _webui_strlen(script);
    if (js_len < 1)
        return;

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[e->window];

    if (!_webui_mutex_is_connected(win, WEBUI_MUTEX_GET_STATUS))
        return;

    // Packet Protocol Format:
    // [...]
    // [CMD]
    // [Script]

    // Send the packet to a single client
    _webui_send_client(win, _webui.clients[e->connection_id], 0, WEBUI_CMD_JS_QUICK, script, js_len, false);
}

void webui_run(size_t window, const char* script) {

    #ifdef WEBUI_LOG
    printf("[User] webui_run([%zu])\n", window);
    printf("[User] webui_run([%zu]) -> Script: [%s]\n", window, script);
    #endif

    // Initialization
    _webui_init();

    size_t js_len = _webui_strlen(script);
    if (js_len < 1)
        return;

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    if (!_webui_mutex_is_connected(win, WEBUI_MUTEX_GET_STATUS))
        return;

    // Packet Protocol Format:
    // [...]
    // [CMD]
    // [Script]

    // Send the packet to all clients because no need for client's response
    _webui_send_all(win, 0, WEBUI_CMD_JS_QUICK, script, js_len);
}

void webui_set_file_handler(size_t window, const void*(*handler)(const char* filename, int* length)) {

    if (handler == NULL)
        return;

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Set the new `files_handler`
    win->files_handler = handler;
    // And reset any previous `files_handler_window`
    win->files_handler_window = NULL;
}

void webui_set_file_handler_window(size_t window, const void*(*handler)(size_t window, const char* filename, int* length)) {

    if (handler == NULL)
        return;

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Reset any previous `files_handler`
    win->files_handler = NULL;
    // And set `files_handler_window`
    win->files_handler_window = handler;
}

bool webui_script_client(webui_event_t* e, const char* script, size_t timeout,
    char* buffer, size_t buffer_length) {

    #ifdef WEBUI_LOG
    printf("[User] webui_script_client([%zu])\n", e->window);
    printf("[User] webui_script_client([%zu]) -> Script [%s] \n", e->window, script);
    printf("[User] webui_script_client([%zu]) -> Response Buffer @ 0x%p \n", e->window, buffer);
    printf("[User] webui_script_client([%zu]) -> Response Buffer Size %zu bytes \n", e->window, buffer_length);
    #endif

    // Initializing response buffer
    if (buffer_length > 0) {
        memset(buffer, 0, buffer_length); 
    }

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[e->window];

    if (!_webui_mutex_is_connected(win, WEBUI_MUTEX_GET_STATUS))
        return false;

    size_t js_len = _webui_strlen(script);

    if (js_len < 1)
        return false;

    // Initializing pipe
    _webui_mutex_lock(&_webui.mutex_js_run);
    uint16_t run_id = _webui_get_run_id();
    _webui.run_done[run_id] = false;
    _webui.run_error[run_id] = false;
    _webui.run_userBuffer[run_id] = buffer;
    _webui.run_userBufferLen[run_id] = buffer_length;
    _webui_mutex_unlock(&_webui.mutex_js_run);

    // Packet Protocol Format:
    // [...]
    // [CMD]
    // [Script]

    // Send the packet to a single specific client and wait for response
    _webui_send_client(win, _webui.clients[e->connection_id], run_id, WEBUI_CMD_JS, script, js_len, false);

    bool js_status = false;

    // Wait for UI response
    if (timeout < 1 || timeout > 86400) {

        // Wait forever
        for (;;) {
            _webui_sleep(1);
            _webui_mutex_lock(&_webui.mutex_js_run);
            js_status = _webui.run_done[run_id];
            _webui_mutex_unlock(&_webui.mutex_js_run);
            if (js_status)
                break;
        }
    } else {

        // Using timeout
        _webui_timer_t timer;
        _webui_timer_start(&timer);
        for (;;) {
            _webui_sleep(1);
            _webui_mutex_lock(&_webui.mutex_js_run);
            js_status = _webui.run_done[run_id];
            _webui_mutex_unlock(&_webui.mutex_js_run);
            if (js_status)
                break;
            if (_webui_timer_is_end(&timer, (timeout * 1000)))
                break;
        }
    }

    if (js_status) {

        #ifdef WEBUI_LOG
        printf(
            "[User] webui_script -> Response found. User buffer len: %zu bytes \n",
            _webui.run_userBufferLen[run_id]
        );
        printf(
            "[User] webui_script -> Response found. User buffer data (ASCII): [%s] \n",
            _webui.run_userBuffer[run_id]
        );
        #endif

        return !_webui.run_error[run_id];
    } else {

        #ifdef WEBUI_LOG
        printf("[User] webui_script -> No Response is found. \n");
        #endif
    }

    return false;
}

bool webui_script(size_t window, const char* script, size_t timeout,
    char* buffer, size_t buffer_length) {

    #ifdef WEBUI_LOG
    printf("[User] webui_script([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[window];

    // Stop if multi-client mode is enabled.
    // we can't send and receive from all clients
    if (_webui.config.multi_client) {
        #ifdef WEBUI_LOG
        printf("[User] webui_script() -> Multi-client mode is enabled, stop.\n");
        #endif
        // Initializing response buffer
        if (buffer_length > 0) {
            memset(buffer, 0, buffer_length); 
        }
        return false;
    }

    // New Event
    webui_event_t e;
    e.window = window;
    e.connection_id = 0;
    
    // Get the single client ID of this current window
    // because we are in single client mode, and we need
    // to wait for this client's response.
    if (!_webui_connection_get_id(win, win->single_client, &e.connection_id))
        return false;
    if (_webui.clients[e.connection_id] == NULL)
        return false;

    return webui_script_client(&e, script, timeout, buffer, buffer_length);
}

static uint32_t _webui_generate_random_uint32() {
    uint32_t timestamp = (uint32_t) time(NULL);
    // Get the higher 16 bits
    uint32_t high = ((uint32_t) rand()&0xFFFF) + ((timestamp >> 16)&0xFFFF);
    // Get the lower 16 bits
    uint32_t low = ((uint32_t) rand()&0xFFFF) + (timestamp&0xFFFF);
    // Combine
    return (high << 16) | low;
}

size_t webui_new_window(void) {

    #ifdef WEBUI_LOG
    printf("[User] webui_new_window()\n");
    #endif

    // Create a new window
    return webui_new_window_id(webui_get_new_window_id());
}

size_t webui_new_window_id(size_t num) {

    #ifdef WEBUI_LOG
    printf("[User] webui_new_window_id([%zu])\n", num);
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return 0;

    // Check window ID
    if (num < 1 || num > WEBUI_MAX_IDS)
        return 0;

    // Destroy the window if already exist
    if (_webui.wins[num] != NULL)
        webui_destroy(num);

    // Create a new window
    _webui_window_t* win = (_webui_window_t* ) _webui_malloc(sizeof(_webui_window_t));
    _webui.wins[num] = win;

    // Mutex Initialisation
    _webui_mutex_init(&win->mutex_win_exit_now);
    _webui_mutex_init(&win->mutex_webview_update);
    _webui_condition_init(&win->condition_webview_update);

    // Initialisation
    win->ws_block = _webui.config.ws_block;
    win->num = num;
    win->browser_path = (char*)_webui_malloc(WEBUI_MAX_PATH);
    win->server_root_path = (char*)_webui_malloc(WEBUI_MAX_PATH);
    if (_webui_is_empty(_webui.default_server_root_path))
        WEBUI_SN_PRINTF_DYN(win->server_root_path, WEBUI_MAX_PATH, "%s", WEBUI_DEFAULT_PATH);
    else
        WEBUI_SN_PRINTF_DYN(win->server_root_path, WEBUI_MAX_PATH, "%s", _webui.default_server_root_path);

    // Default window dimensions
    win->width = WEBUI_DEF_WIDTH;
    win->height = WEBUI_DEF_HEIGHT;

    // Default window style
    win->resizable = true;

    // Calculate center
    webui_set_center(num);

    // Auto bind JavaScript-Bridge Core API Handler
    webui_bind(num, "__webui_core_api__", _webui_bridge_api_handler);

    #ifdef WEBUI_LOG
    printf("[User] webui_new_window_id() -> New window #%zu @ 0x%p\n", num, win);
    #endif

    return num;
}

size_t webui_get_new_window_id(void) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_new_window_id()\n");
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return 0;

    for (size_t i = 1; i < WEBUI_MAX_IDS; i++) {
        if (_webui.wins[i] == NULL && !_webui.wins_reserved[i]) {
            _webui.wins_reserved[i] = true;
            return i;
        }
    }

    // We should never reach here
    WEBUI_ASSERT("webui_get_new_window_id() failed");
    return 0;
}

void webui_set_kiosk(size_t window, bool status) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_kiosk([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    win->kiosk_mode = status;
}

void webui_set_custom_parameters(size_t window, char* params) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_custom_parameters([%zu], [%s])\n", window, params);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Always free old data to allow user to clear custom params
    // by passing an empty `params`.
    _webui_free_mem((void*)win->custom_parameters);
    win->custom_parameters = NULL;

    // Check size
    size_t len = _webui_strlen(params);
    if (len < 1)
        return;

    // Set new
    win->custom_parameters = (char*)_webui_malloc(len);
    WEBUI_STR_COPY_DYN(win->custom_parameters, len, params);
}

void webui_set_resizable(size_t window, bool status) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_resizable([%zu], [%d])\n", window, status);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    win->resizable = status;
}

void webui_set_high_contrast(size_t window, bool status) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_high_contrast([%zu], [%d])\n", window, status);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    win->disable_browser_high_contrast = !status;
}

bool webui_browser_exist(size_t browser) {

    #ifdef WEBUI_LOG
    printf("[User] webui_browser_exist([%zu])\n", browser);
    #endif

    return _webui_browser_exist(NULL, browser);
}

bool webui_is_high_contrast(void) {

    #ifdef WEBUI_LOG
    printf("[User] webui_is_high_contrast()\n");
    #endif

    // Initialization
    _webui_init();

    bool is_enabled = false;

    #ifdef _WIN32
        char hc[WEBUI_MAX_PATH];
        if (_webui_get_windows_reg_value(
            HKEY_CURRENT_USER,
            L"Control Panel\\Accessibility\\HighContrast",
            L"Flags",
            hc))
        {
            long flags = strtol(hc, NULL, 10);
            if (flags != LONG_MIN && flags != LONG_MAX) {
                is_enabled = ((flags&0x01) == 1);
            }
        }
    #elif __linux__
        FILE* process_output;
        char buf[128];
        process_output = popen("gsettings get org.gnome.desktop.a11y.interface high-contrast", "r");
        if (process_output != NULL) {
            if (fgets(buf, sizeof(buf), process_output) != NULL) {
                is_enabled = (strstr(buf, "true") != NULL);
            }
            pclose(process_output);
        }
    #else
        FILE* process_output;
        char buf[128];
        process_output = popen("defaults read -g AppleInterfaceStyle", "r");
        if (process_output != NULL) {
            if (fgets(buf, sizeof(buf), process_output) != NULL) {
                is_enabled = (strstr(buf, "Dark") != NULL);
            }
            pclose(process_output);
        }
    #endif

    #ifdef WEBUI_LOG
    printf("[User] webui_is_high_contrast() -> %d\n", is_enabled);
    #endif

    return is_enabled;
}

void webui_close_client(webui_event_t* e) {

    #ifdef WEBUI_LOG
    printf("[User] webui_close_client([%zu])\n", e->window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[e->window];

    // Remove cookies
    // _webui_client_cookies_free(win, _webui.clients[e->connection_id]);

    // Packet Protocol Format:
    // [...]
    // [CMD]

    // Send the packet to a single client
    _webui_send_client(win, _webui.clients[e->connection_id], 0, WEBUI_CMD_CLOSE, NULL, 0, false);

    // Forced close
    mg_close_connection(_webui.clients[e->connection_id]);
}

void webui_close(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_close([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Close
    if (!win->webView) {
        if (_webui_mutex_is_connected(win, WEBUI_MUTEX_GET_STATUS)) {
            // Packet Protocol Format:
            // [...]
            // [CMD]
            // Send the packet
            _webui_send_all(win, 0, WEBUI_CMD_CLOSE, NULL, 0);
        }
    }
    else {
        // Stop WebView thread if any
        if (win->webView) {
            win->webView->stop = true;
            _webui_webview_update(win);
        }
    }
}

void webui_destroy(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_destroy([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    if (win->server_running) {

        // Freindly close
        webui_close(window);

        // Wait for server threads to stop
        _webui_timer_t timer_1;
        _webui_timer_start(&timer_1);
        for (;;) {
            _webui_sleep(10);
            if (!win->server_running)
                break;
            if (_webui_timer_is_end(&timer_1, 2500))
                break;
        }

        if (win->server_running) {

            #ifdef WEBUI_LOG
            printf("[User] webui_destroy([%zu]) -> Forced close\n", window);
            #endif

            // Forced close
            _webui_mutex_is_connected(win, WEBUI_MUTEX_SET_FALSE);

            // Wait for server threads to stop
            _webui_timer_t timer_2;
            _webui_timer_start(&timer_2);
            for (;;) {
                _webui_sleep(10);
                if (!win->server_running)
                    break;
                if (_webui_timer_is_end(&timer_2, 1500))
                    break;
            }
        }
    }

    // Free memory resources
    _webui_free_mem((void*)win->url);
    _webui_free_mem((void*)win->html);
    _webui_free_mem((void*)win->icon);
    _webui_free_mem((void*)win->icon_type);
    _webui_free_mem((void*)win->browser_path);
    _webui_free_mem((void*)win->profile_path);
    _webui_free_mem((void*)win->profile_name);
    _webui_free_mem((void*)win->server_root_path);

    // Free events
    for (size_t i = 1; i < WEBUI_MAX_IDS; i++) {
        if (win->events[i] != NULL)
            _webui_free_mem((void*)win->events[i]);
    }

    // Free Mutex
    _webui_condition_destroy(&win->condition_webview_update);
    _webui_mutex_destroy(&win->mutex_webview_update);
    _webui_mutex_destroy(&win->mutex_win_exit_now);

    // Free window struct
    _webui_free_mem((void*)_webui.wins[window]);
    _webui.wins[window] = NULL;
    _webui.wins_reserved[window] = false;
}

bool webui_is_shown(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_is_shown([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[window];

    return _webui_mutex_is_connected(win, WEBUI_MUTEX_GET_STATUS);
}

void webui_set_icon(size_t window, const char* icon, const char* icon_type) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_icon([%zu], [%s], [%s])\n", window, icon, icon_type);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Some wrappers do not guarantee pointers stay valid,
    // so, let's make our copy.

    // Icon
    size_t len = _webui_strlen(icon);
    const char* icon_cpy = (const char*)_webui_malloc(len);
    memcpy((char*)icon_cpy, icon, len);

    // Icon Type
    len = _webui_strlen(icon_type);
    const char* icon_type_cpy = (const char*)_webui_malloc(len);
    memcpy((char*)icon_type_cpy, icon_type, len);

    // Clean old sets if any
    if (win->icon != NULL)
        _webui_free_mem((void*)win->icon);
    if (win->icon_type != NULL)
        _webui_free_mem((void*)win->icon_type);

    win->icon = icon_cpy;
    win->icon_type = icon_type_cpy;
}

void webui_navigate_client(webui_event_t* e, const char* url) {

    #ifdef WEBUI_LOG
    printf("[User] webui_navigate_client([%zu], [%s])\n", e->window, url);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[e->window];

    // Web-Browser Window
    if (!win->webView) {

        if (!_webui_mutex_is_connected(win, WEBUI_MUTEX_GET_STATUS))
            return;

        // Packet Protocol Format:
        // [...]
        // [CMD]
        // [URL]

        // Send the packet to a single client
        _webui_send_client(win, _webui.clients[e->connection_id], 
            0, WEBUI_CMD_NAVIGATION, url, _webui_strlen(url), false
        );
    }
}

void webui_navigate(size_t window, const char* url) {

    #ifdef WEBUI_LOG
    printf("[User] webui_navigate([%zu], [%s])\n", window, url);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Web-Browser Window
    if (!win->webView) {

        if (!_webui_mutex_is_connected(win, WEBUI_MUTEX_GET_STATUS))
            return;

        // Packet Protocol Format:
        // [...]
        // [CMD]
        // [URL]

        // Send the packet
        _webui_send_all(win, 0, WEBUI_CMD_NAVIGATION, url, _webui_strlen(url));
    }
    else {
        // WebView
        _webui_free_mem((void*) win->webView->url);

        #ifdef _WIN32
        wchar_t* wURL = NULL;
        _webui_str_to_wide(url, &wURL);
        win->webView->url = wURL;
        #else
        char* url_cp = _webui_str_dup(url);
        win->webView->url = url_cp;
        #endif

        win->webView->navigate = true;
        _webui_webview_update(win);
    }
}

void webui_clean(void) {

    #ifdef WEBUI_LOG
    printf("[User] webui_clean()\n");
    #endif

    // Initialization
    _webui_init();

    // Final memory cleaning
    _webui_clean();
}

void webui_delete_all_profiles(void) {

    #ifdef WEBUI_LOG
    printf("[User] webui_delete_all_profiles()\n");
    #endif

    // Initialization
    _webui_init();

    // Loop trough all windows
    for (size_t i = 1; i < WEBUI_MAX_IDS; i++) {
        if (_webui.wins[i] != NULL) {
            webui_delete_profile(i);
        }
    }
}

void webui_delete_profile(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_delete_profile([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    if (_webui_folder_exist(win->profile_path)) {

        if (win->current_browser == Firefox) {

            // Delete Firefox profile

            #ifdef _WIN32
            // Windows
            _webui_remove_firefox_profile_ini(
                "%APPDATA%\\Mozilla\\Firefox\\profiles.ini", win->profile_name
            );
            _webui_delete_folder(win->profile_path);
            #elif __linux__
            // Linux
            _webui_remove_firefox_profile_ini("~/.mozilla/firefox/profiles.ini", win->profile_name);
            _webui_remove_firefox_profile_ini(
                "~/snap/firefox/common/.mozilla/firefox/profiles.ini", win->profile_name
            );
            _webui_delete_folder(win->profile_path);
            #else
            // macOS
            _webui_remove_firefox_profile_ini(
                "~/Library/Application Support/Firefox/profiles.ini", win->profile_name
            );
            _webui_delete_folder(win->profile_path);
            #endif
        } else {

            // Delete Chromium-based profile
            _webui_delete_folder(win->profile_path);
        }
    }
}

const char* webui_start_server(size_t window, const char* content) {

    #ifdef WEBUI_LOG
    printf("[User] webui_start_server([%zu])\n", window);
    #endif

    if (_webui_is_empty(content))
        return "";
    
    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return "";
    _webui_window_t* win = _webui.wins[window];

    // Check
    if (win->server_running)
        return "";

    // Make `wait()` waits forever
    webui_set_timeout(0);

    // Start the window without any GUI
    if (webui_show_browser(window, content, NoBrowser)) {
        return webui_get_url(window);
    }

    return "";
}

bool webui_show_client(webui_event_t* e, const char* content) {

    #ifdef WEBUI_LOG
    printf("[User] webui_show_client([%zu])\n", e->window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[e->window];

    // Show the window using WebView or using any browser
    win->allow_browser = true;
    win->allow_webview = true;

    // Show for single a client
    return _webui_show(win, _webui.clients[e->connection_id], content, AnyBrowser);
}

bool webui_show(size_t window, const char* content) {

    #ifdef WEBUI_LOG
    printf("[User] webui_show([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[window];

    // Show the window using WebView or using any browser
    win->allow_browser = true;
    win->allow_webview = true;

    // Show for all connected clients
    return _webui_show(win, NULL, content, AnyBrowser);
}

bool webui_show_wv(size_t window, const char* content) {

    #ifdef WEBUI_LOG
    printf("[User] webui_show_wv([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[window];

    // Show the window using WebView only
    win->allow_browser = false;
    win->allow_webview = true;

    // Show for all connected clients
    return _webui_show(win, NULL, content, Webview);
}

bool webui_show_browser(size_t window, const char* content, size_t browser) {

    #ifdef WEBUI_LOG
    printf("[User] webui_show_browser([%zu], [%zu])\n", window, browser);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[window];

    // Show the window using a specific browser only
    win->allow_browser = (browser == Webview ? false : true);
    win->allow_webview = (browser == Webview ? true : false);

    // Show for all connected clients
    return _webui_show(win, NULL, content, browser);
}

void* webui_get_context(webui_event_t* e) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_context()\n");
    #endif

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[e->window];

    // Search
    size_t cb_index = 0;
    if (_webui_get_cb_index(win, e->element, &cb_index)) {
        // Get context
        #ifdef WEBUI_LOG
        printf("[User] webui_get_context() -> Found context at %p\n", win->cb_context[cb_index]);
        #endif
        return win->cb_context[cb_index];
    }

    return NULL;
}

void webui_set_context(size_t window, const char* element, void* context) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_context([%zu])\n", window);
    printf("[User] webui_set_context() -> Element: [%s]\n", element);
    printf("[User] webui_set_context() -> Context: [%p]\n", context);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];
    
    // Get bind Index
    // We should use `webui_bind()` with NULL to make `webui_set_context()`
    // works fine if user call it before or after `webui_bind()`.
    size_t cb_index = webui_bind(window, element, NULL);

    // Set context
    win->cb_context[cb_index] = context;

    #ifdef WEBUI_LOG
    printf("[User] webui_set_context() -> Context saved at %zu\n", cb_index);
    #endif
}

size_t webui_bind(size_t window, const char* element, void(*func)(webui_event_t* e)) {

    #ifdef WEBUI_LOG
    printf("[User] webui_bind([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[window];

    // Search
    size_t cb_index = 0;
    bool exist = _webui_get_cb_index(win, element, &cb_index);

    // Free old ID
    size_t index = (exist ? cb_index : _webui.cb_count++);
    _webui_free_mem((void*)win->html_elements[index]);

    // All events binding
    if (_webui_is_empty(element)) {
        // Empty Element ID Binding (New / Update)
        win->html_elements[index] = "";
        if (func != NULL) {
            win->has_all_events = true;
            win->cb[index] = func;
            #ifdef WEBUI_LOG
            printf("[User] webui_bind() -> Save bind (all events) index %zu, address 0x%p\n", index, func);
            #endif
        }
        return index;
    } else {
        // Non-empty Element ID Binding (New / Update)
        const char* element_cpy = (const char*)_webui_str_dup(element);
        win->html_elements[index] = element_cpy;
        if (func != NULL) {
            win->cb[index] = func;
            #ifdef WEBUI_LOG
            printf("[User] webui_bind() -> Save bind index %zu, address 0x%p\n", index, func);
            #endif

            // Send to all connected clients the new binding ID
            // Packet Protocol Format:

            // [...]
            // [CMD]
            // [NewElement]
            // Send the packet

            _webui_send_all(
                win, 0, WEBUI_CMD_ADD_ID,
                element, _webui_strlen(element_cpy)
            );        
        }
    }

    return index;
}

size_t webui_get_best_browser(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_best_browser([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return 1; // 1. Default recommended web browser
    _webui_window_t* win = _webui.wins[window];
    
    return _webui_find_the_best_browser(win);
}

const char* webui_get_string_at(webui_event_t* e, size_t index) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_string_at([%zu])\n", index);
    #endif

    // Initialization
    _webui_init();

    if (index > WEBUI_MAX_ARG)
        return NULL;

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return NULL;
    _webui_window_t* win = _webui.wins[e->window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[e->event_number];
    if (event_inf == NULL)
        return NULL;

    if (event_inf->event_data[index] != NULL) {
        size_t len = event_inf->event_size[index];
        if (len > 0 && len <= WEBUI_MAX_BUF)
            return (const char*)event_inf->event_data[index];
    }

    return "";
}

size_t webui_get_count(webui_event_t* e) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_count()\n");
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[e->window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[e->event_number];
    if (event_inf == NULL)
        return 0;

    return event_inf->count;
}

long long int webui_get_int_at(webui_event_t* e, size_t index) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_int_at([%zu])\n", index);
    #endif

    // Initialization&Dereference
    // are done by webui_get_string()

    if (index > WEBUI_MAX_ARG)
        return 0;

    const char* str = webui_get_string_at(e, index);
    if (str == NULL)
        return 0;

    size_t len = _webui_strlen(str);
    if (len > 0 && len <= 20) {
        // 64-bit max is -9,223,372,036,854,775,808 (20 character)
        char* endptr;
        return strtoll((const char*)str, &endptr, 10);
    }

    return 0;
}

double webui_get_float_at(webui_event_t* e, size_t index) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_float_at([%zu])\n", index);
    #endif

    // Initialization&Dereference
    // are done by webui_get_string()

    if (index > WEBUI_MAX_ARG)
        return 0.0;

    const char* str = webui_get_string_at(e, index);
    if (str == NULL)
        return 0.0;

    size_t len = _webui_strlen(str);
    if (len > 0 && len <= 20) {
        // 64-bit max is -9,223,372,036,854,775,808 (20 character)
        char* endptr;
        return strtod(str, &endptr);
    }

    return 0.0;
}

bool webui_get_bool_at(webui_event_t* e, size_t index) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_bool_at([%zu])\n", index);
    #endif

    // Initialization&Dereference
    // are done by webui_get_string()

    if (index > WEBUI_MAX_ARG)
        return false;

    const char* str = webui_get_string_at(e, index);
    if (str == NULL)
        return false;

    if (str[0] == '0' || str[0] == 'f' || str[0] == 'F') // `0` | `false` | `FALSE`
        return false;

    return true;
}

size_t webui_get_size_at(webui_event_t* e, size_t index) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_size_at([%zu])\n", index);
    #endif

    // Initialization
    _webui_init();

    if (index > WEBUI_MAX_ARG)
        return 0;

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[e->window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[e->event_number];
    if (event_inf == NULL)
        return 0;

    return event_inf->event_size[index];
}

const char* webui_get_string(webui_event_t* e) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_string()\n");
    #endif

    return webui_get_string_at(e, 0);
}

long long int webui_get_int(webui_event_t* e) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_int()\n");
    #endif

    return webui_get_int_at(e, 0);
}

double webui_get_float(webui_event_t* e) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_float()\n");
    #endif

    return webui_get_float_at(e, 0);
}

bool webui_get_bool(webui_event_t* e) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_bool()\n");
    #endif

    return webui_get_bool_at(e, 0);
}

size_t webui_get_size(webui_event_t* e) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_size()\n");
    #endif

    return webui_get_size_at(e, 0);
}

void webui_return_int(webui_event_t* e, long long int n) {

    #ifdef WEBUI_LOG
    printf("[User] webui_return_int([%lld])\n", n);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[e->window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[e->event_number];
    if (event_inf == NULL)
        return;

    // Free
    if (event_inf->response != NULL)
        _webui_free_mem((void*)event_inf->response);

    // Int to Str
    // 64-bit max is -9,223,372,036,854,775,808 (20 character)
    char* buf = (char*)_webui_malloc(20);
    WEBUI_SN_PRINTF_DYN(buf, 20, "%lld", n);

    // Set response
    event_inf->response = buf;

    // Async response
    if (_webui.config.asynchronous_response) {
        _webui_mutex_lock(&_webui.mutex_async_response);
        event_inf->done = true;
        _webui_mutex_unlock(&_webui.mutex_async_response);
    }
}

void webui_return_float(webui_event_t* e, double f) {

    #ifdef WEBUI_LOG
    printf("[User] webui_return_float([%f])\n", f);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[e->window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[e->event_number];
    if (event_inf == NULL)
        return;

    // Free
    if (event_inf->response != NULL)
        _webui_free_mem((void*)event_inf->response);

    // Float to Str
    // 64-bit max is -9,223,372,036,854,775,808 (20 character)
    char* buf = (char*)_webui_malloc(20);
    WEBUI_SN_PRINTF_DYN(buf, 20, "%lf", f);

    // Set response
    event_inf->response = buf;

    // Async response
    if (_webui.config.asynchronous_response) {
        _webui_mutex_lock(&_webui.mutex_async_response);
        event_inf->done = true;
        _webui_mutex_unlock(&_webui.mutex_async_response);
    }
}

void webui_return_string(webui_event_t* e, const char* s) {

    #ifdef WEBUI_LOG
    printf("[User] webui_return_string([%s])\n", s);
    #endif

    if (_webui_is_empty(s))
        return;

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[e->window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[e->event_number];
    if (event_inf == NULL)
        return;

    // Free
    if (event_inf->response != NULL)
        _webui_free_mem((void*)event_inf->response);

    // Copy Str
    size_t len = _webui_strlen(s);
    char* buf = (char*)_webui_malloc(len);
    memcpy(buf, s, len);

    // Set response
    event_inf->response = buf;

    // Async response
    if (_webui.config.asynchronous_response) {
        _webui_mutex_lock(&_webui.mutex_async_response);
        event_inf->done = true;
        _webui_mutex_unlock(&_webui.mutex_async_response);
    }
}

size_t webui_get_last_error_number() {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_last_error_number()\n");
    #endif

    // TODO: Add error code.
    return 0;
}

const char* webui_get_last_error_message() {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_last_error_message()\n");
    #endif

    // TODO: Add error message.
    return "Unknown error.";
}

void webui_return_bool(webui_event_t* e, bool b) {

    #ifdef WEBUI_LOG
    printf("[User] webui_return_bool([%d])\n", b);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[e->window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[e->event_number];
    if (event_inf == NULL)
        return;

    // Free
    if (event_inf->response != NULL)
        _webui_free_mem((void*)event_inf->response);

    // Bool to Str
    int len = 1;
    char* buf = (char*)_webui_malloc(len);
    WEBUI_SN_PRINTF_DYN(buf, len, "%d", b);

    // Set response
    event_inf->response = buf;

    // Async response
    if (_webui.config.asynchronous_response) {
        _webui_mutex_lock(&_webui.mutex_async_response);
        event_inf->done = true;
        _webui_mutex_unlock(&_webui.mutex_async_response);
    }
}

size_t webui_get_parent_process_id(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_parent_process_id([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[window];

    #if defined(_WIN32)
    return (size_t)GetCurrentProcessId();
    #else
    return (size_t)getpid();
    #endif
}

const char* webui_get_mime_type(const char* file) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_mime_type([%s])\n", file);
    #endif

    // Initialization
    _webui_init();

    return mg_get_builtin_mime_type(file);
}

size_t webui_get_free_port(void) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_free_port()\n");
    #endif

    // Initialization
    _webui_init();

    return _webui_get_free_port();
}

size_t webui_get_port(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_port([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[window];

    return win->server_port;
}

bool webui_set_tls_certificate(const char* certificate_pem, const char* private_key_pem) {
    (void)certificate_pem;
    (void)private_key_pem;
    #ifdef WEBUI_LOG
    printf("[User] webui_set_tls_certificate()\n");
    #endif

    // Initialization
    _webui_init();

    #ifdef WEBUI_TLS
    if (!_webui_is_empty(certificate_pem) && !_webui_is_empty(private_key_pem)) {

        // Check size
        size_t certificate_len = _webui_strlen(certificate_pem);
        size_t private_key_len = _webui_strlen(private_key_pem);
        if (certificate_len >= WEBUI_SSL_SIZE || private_key_len >= WEBUI_SSL_SIZE)
            return false;

        // Check certificate validity
        if (!_webui_check_certificate(certificate_pem, private_key_pem)) {
            #ifdef WEBUI_LOG
            unsigned long err = ERR_get_error();
            char err_buf[1024];
            ERR_error_string_n(err, err_buf, sizeof(err_buf));
            printf("[User] webui_set_tls_certificate() -> Invalid certificate:\n%s\n", err_buf);
            #endif
            return false;
        }

        // Free generated self-signed
        _webui_free_mem((void*)_webui.root_cert);
        _webui_free_mem((void*)_webui.root_key);
        _webui_free_mem((void*)_webui.ssl_cert);
        _webui_free_mem((void*)_webui.ssl_key);

        // Set user TLS
        char* ssl_cert = (char*)_webui_malloc(certificate_len);
        char* ssl_key = (char*)_webui_malloc(private_key_len);
        WEBUI_SN_PRINTF_DYN(ssl_cert, certificate_len, "%s", certificate_pem);
        WEBUI_SN_PRINTF_DYN(ssl_key, private_key_len, "%s", private_key_pem);
        _webui.ssl_cert = ssl_cert;
        _webui.ssl_key = ssl_key;

        #ifdef WEBUI_LOG
        printf("[User] webui_set_tls_certificate() -> SSL/TLS Certificate:\n");
        printf("%s\n", (const char*)_webui.ssl_cert);
        printf("%s\n", (const char*)_webui.ssl_key);
        #endif

        return true;
    }
    #else
        WEBUI_ASSERT("SSL/TLS is not available in this library. "
            "Please use the secure version of WebUI library");
    #endif

    return false;
}

void webui_set_config(webui_config option, bool status) {

    #ifdef WEBUI_LOG
    printf("[User] webui_config([%d], [%d])\n", option, status);
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return;

    switch (option) {
        case show_wait_connection:
            _webui.config.show_wait_connection = status;
            break;
        case folder_monitor:
            _webui.config.folder_monitor = status;
            break;
        case multi_client:
            _webui.config.multi_client = status;
            break;
        case use_cookies:
            _webui.config.use_cookies = status;
            break;
        case asynchronous_response:
            _webui.config.asynchronous_response = status;
            break;
        case ui_event_blocking:
            _webui.config.ws_block = status;
            // Update all created windows
            for (size_t i = 1; i < WEBUI_MAX_IDS; i++) {
                if (_webui.wins[i] != NULL) {
                    _webui.wins[i]->ws_block = status;
                }
            }
            break;
        #ifdef WEBUI_LOG
        default:
            printf("[User] webui_config -> Unknown option [%d]\n", option);
            break;
        #endif
    }
}

void webui_set_frameless(size_t window, bool status) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_frameless([%zu], [%d])\n", window, status);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    win->frameless = status;
}

void webui_set_transparent(size_t window, bool status) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_transparent([%zu], [%d])\n", window, status);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    win->transparent = status;
}

void webui_set_event_blocking(size_t window, bool status) {
    #ifdef WEBUI_LOG
    printf("[User] webui_set_event_blocking([%zu], [%d])\n", window, status);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    win->ws_block = status;
}

bool webui_set_port(size_t window, size_t port) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_port([%zu], [%zu])\n", window, port);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[window];

    if (_webui_port_is_used(port))
        return false;

    win->custom_server_port = port;
    return true;
}

size_t webui_get_child_process_id(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_child_process_id([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[window];

    return _webui_get_child_process_id(win);
}

void* webui_win32_get_hwnd(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_win32_get_hwnd([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return NULL;
    _webui_window_t* win = _webui.wins[window];

    #ifdef _WIN32
    if (_webui.is_webview) {
        // WebView Window
        if (win->webView) {
            return win->webView->hwnd;
        }
    } else {
        // Web Browser Window
        size_t child_pid = _webui_get_child_process_id(win);
        if (child_pid == 0) {
            return NULL;
        }
        HWND hwnd = NULL;
        int max_iterations = 10000;
        do {
            hwnd = FindWindowEx(NULL, hwnd, NULL, NULL);
            if (hwnd == NULL) {
                break;
            }
            DWORD pid;
            GetWindowThreadProcessId(hwnd, &pid);
            if (pid == child_pid) {
                return hwnd;
            }
        } while (--max_iterations > 0);
    }
    #endif

    // This API is only available on Windows
    return NULL;
}

void webui_set_hide(size_t window, bool status) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_hide(%zu, %d)\n", window, status);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    win->hide = status;
}

void webui_minimize(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_minimize(%zu)\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    if(win->webView) {
        _webui_wv_minimize(win->webView);
    }
}

void webui_maximize(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_minimize(%zu)\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    if(win->webView) {
        _webui_wv_maximize(win->webView);
    }
}

void webui_set_size(size_t window, unsigned int width, unsigned int height) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_size(%zu, %u, %u)\n", window, width, height);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    if (width < WEBUI_MIN_WIDTH || width > WEBUI_MAX_WIDTH || height < WEBUI_MIN_HEIGHT ||
        height > WEBUI_MAX_HEIGHT) {

        win->size_set = false;
        return;
    }

    win->width = width;
    win->height = height;
    win->size_set = true;

    // Resize the current window
    if (!win->webView) {

        // web-browser window
        if (_webui_mutex_is_connected(win, WEBUI_MUTEX_GET_STATUS)) {
            char script[128];
            WEBUI_SN_PRINTF_STATIC(script, sizeof(script), "window.resizeTo(%u, %u);", width, height);
            webui_run(window, script);
        }
    }
    else {

        // webView window
        if (win->webView) {
            win->webView->width = width;
            win->webView->height = height;
            win->webView->size = true;
            _webui_webview_update(win);
        }
    }
}

void webui_set_minimum_size(size_t window, unsigned int width, unsigned int height) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_minimum_size(%zu, %u, %u)\n", window, width, height);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    if (width < WEBUI_MIN_WIDTH || width > WEBUI_MAX_WIDTH || height < WEBUI_MIN_HEIGHT ||
        height > WEBUI_MAX_HEIGHT) {

        win->minimum_size_set = false;
        return;
    }

    win->minimum_width = width;
    win->minimum_height = height;
    win->minimum_size_set = true;
}

void webui_set_position(size_t window, unsigned int x, unsigned int y) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_position(%zu, %u, %u)\n", window, x, y);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    int X = x;
    int Y = y;

    if (X < WEBUI_MIN_X || X > WEBUI_MAX_X || Y < WEBUI_MIN_Y || Y > WEBUI_MAX_Y) {

        win->position_set = false;
        return;
    }

    win->x = X;
    win->y = Y;
    win->position_set = true;

    // Check if there is atleast one window (UI) running.
    if (_webui.ui) {
        
        // Positioning the current running window
        if (!win->webView) {

            // web-browser window
            if (_webui_mutex_is_connected(win, WEBUI_MUTEX_GET_STATUS)) {
                char script[128];
                WEBUI_SN_PRINTF_STATIC(script, sizeof(script), "window.moveTo(%u, %u);", X, Y);
                webui_run(window, script);
            }
        }
        else {

            // WebView window
            if (win->webView) {
                win->webView->x = X;
                win->webView->y = Y;
                win->webView->position = true;
                _webui_webview_update(win);
            }
        }        
    }
}

void webui_set_center(size_t window) {
    #ifdef WEBUI_LOG
    printf("[User] webui_set_center(%zu)\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    unsigned int screen_width = 0;
    unsigned int screen_height = 0;

    // Get screen dimensions
    #ifdef _WIN32
    screen_width = GetSystemMetrics(SM_CXSCREEN);
    screen_height = GetSystemMetrics(SM_CYSCREEN);
    #elif __APPLE__
    CGRect screenRect = CGDisplayBounds(CGMainDisplayID());
    screen_width = (unsigned int)screenRect.size.width;
    screen_height = (unsigned int)screenRect.size.height;
    #elif __linux__
    // GTK and Webkit Dynamic Load
    if (!libgtk || !libwebkit) {
        if (_webui_load_gtk_and_webkit()) {
            void* display = gdk_display_get_default();
            if (display) {
                void* monitor = gdk_display_get_primary_monitor(display);
                if (monitor) {
                    GdkRectangle geometry;
                    gdk_monitor_get_geometry(monitor, &geometry);
                    screen_width = (unsigned int)geometry.width;
                    screen_height = (unsigned int)geometry.height;
                }
            }            
        }
    }
    #endif

    #ifdef WEBUI_LOG
    printf("[User] webui_set_center() -> Screen dimensions: width=%u, height=%u\n", screen_width, screen_height);
    #endif

    // Default window dimensions
    win->width = (win->width > 0 ? win->width : WEBUI_DEF_WIDTH);
    win->height = (win->height > 0 ? win->height : WEBUI_DEF_HEIGHT);

    if (screen_width >= 100 && screen_height >= 100) {
        if (win->width >= WEBUI_MIN_WIDTH && win->height >= WEBUI_MIN_HEIGHT) {
            // Calculate center coordinates
            unsigned int center_x = (screen_width - win->width) / 2;
            unsigned int center_y = (screen_height - win->height) / 2;
            #ifdef WEBUI_LOG
            printf("[User] webui_set_center() -> Window dimensions: width=%u, height=%u\n", win->width, win->height);
            printf("[User] webui_set_center() -> Calculated center positions: x=%u, y=%u\n", center_x, center_y);
            #endif
            // Set window center position
            webui_set_position(window, center_x, center_y);
        }
    }
}

void webui_set_profile(size_t window, const char* name, const char* path) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_profile([%s], [%s])\n", name, path);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Some wrappers do not guarantee pointers stay valid,
    // so, let's make our copy.

    char* name_cpy = NULL;
    size_t len = _webui_strlen(name);
    if (len > 0) {
        name_cpy = (char*)_webui_malloc(len);
        memcpy((char*)name_cpy, name, len);
    }

    char* path_cpy = NULL;
    len = _webui_strlen(path);
    if (len > 0) {
        path_cpy = (char*)_webui_malloc(len);
        memcpy((char*)path_cpy, path, len);
    }

    // Free
    if (win->profile_name != NULL)
        _webui_free_mem((void*)win->profile_name);
    if (win->profile_path != NULL)
        _webui_free_mem((void*)win->profile_path);

    // Save
    win->profile_name = name_cpy;
    win->profile_path = path_cpy;
    win->custom_profile = true;

    // Default local machine profile
    if (name_cpy == NULL && path_cpy == NULL)
        win->default_profile = true;
    else
        win->default_profile = false;
}

void webui_set_proxy(size_t window, const char* proxy_server) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_proxy([%s])\n", proxy_server);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Some wrappers do not guarantee pointers stay valid,
    // so, let's make our copy.

    char* proxy_server_cpy = NULL;
    size_t len = _webui_strlen(proxy_server);
    if (len > 0) {
        proxy_server_cpy = (char*)_webui_malloc(len);
        memcpy((char*)proxy_server_cpy, proxy_server, len);
    }

    // Free
    if (win->proxy_server != NULL)
        _webui_free_mem((void*)win->proxy_server);

    // Save
    win->proxy_server = proxy_server_cpy;

    // Set
    if (_webui_is_empty(win->proxy_server))
        // Disable the proxy because the server
        // address is an empty string
        win->proxy_set = false;
    else
        // Enable proxy
        win->proxy_set = true;
}

void webui_open_url(const char* url) {

    #ifdef WEBUI_LOG
    printf("[User] webui_open_url([%s])\n", url);
    #endif

    // Initialization
    _webui_init();

    _webui_open_url_native(url);
}

const char* webui_get_url(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_get_url([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return NULL;
    _webui_window_t* win = _webui.wins[window];

    // Check if local server is started
    if (_webui_is_empty(win->url)) {
        // Start local server
        bool backup = _webui.config.show_wait_connection;
        _webui.config.show_wait_connection = true;
        webui_show_browser(window, "<html><head><script src=\"webui.js\"></script></head></html>", NoBrowser);
        _webui.config.show_wait_connection = backup;
    }

    // Get local IP of first NIC
    const char *ip = _webui_get_local_ip();
    if (ip == NULL)
        ip = "127.0.0.1";
    if (win->public_url != NULL)
        _webui_free_mem((void*)win->public_url);
    win->public_url = (char*)_webui_malloc(64); // [http][ip][port]
    WEBUI_SN_PRINTF_DYN(win->public_url, 64, WEBUI_HTTP_PROTOCOL "%s:%zu", ip, win->server_port);
    _webui_free_mem((void*)ip);

    return (const char*) win->public_url;
}

void webui_set_public(size_t window, bool status) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_public([%zu])\n", window);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    win->is_public = status;
}

void webui_send_raw_client(webui_event_t* e, const char* function, const void* raw, size_t size) {

    #ifdef WEBUI_LOG
    printf("[User] webui_send_raw_client(%zu bytes)\n", size);
    #endif

    if ((size < 1) || (_webui_strlen(function) < 1) || (raw == NULL))
        return;

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[e->window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[e->window];

    // Generate data
    size_t data_len = _webui_strlen(function) + 1 + size;
    char* buf = (char*)_webui_malloc(data_len);

    // Add Function
    size_t p = 0;
    for (size_t i = 0; i < _webui_strlen(function); i++)
        buf[p++] = function [i];

    // Add Null
    buf[p] = 0x00;
    p++;

    // Add Data
    char* ptr = (char*)raw;
    for (size_t i = 0; i < size; i++) {
        buf[p++] = * ptr;
        ptr++;
    }

    // Packet Protocol Format:
    // [...]
    // [CMD]
    // [Function, Null, RawData]

    // Send the packet to single a client
    _webui_send_client(win, _webui.clients[e->connection_id], 
        0, WEBUI_CMD_SEND_RAW, (const char*)buf, data_len, false
    );

    _webui_free_mem((void*)buf);
}

void webui_send_raw(size_t window, const char* function, const void * raw, size_t size) {

    #ifdef WEBUI_LOG
    printf("[User] webui_send_raw(%zu bytes)\n", size);
    #endif

    if ((size < 1) || (_webui_strlen(function) < 1) || (raw == NULL))
        return;

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Generate data
    size_t data_len = _webui_strlen(function) + 1 + size;
    char* buf = (char*)_webui_malloc(data_len);

    // Add Function
    size_t p = 0;
    for (size_t i = 0; i < _webui_strlen(function); i++)
        buf[p++] = function [i];

    // Add Null
    buf[p] = 0x00;
    p++;

    // Add Data
    char* ptr = (char*)raw;
    for (size_t i = 0; i < size; i++) {
        buf[p++] = *ptr;
        ptr++;
    }

    // Packet Protocol Format:
    // [...]
    // [CMD]
    // [Function, Null, RawData]

    // Send the packet
    _webui_send_all(win, 0, WEBUI_CMD_SEND_RAW, (const char*)buf, data_len);
    _webui_free_mem((void*)buf);
}

char* webui_encode(const char* str) {

    #ifdef WEBUI_LOG
    printf("[User] webui_encode()\n");
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return NULL;

    size_t len = _webui_strlen(str);
    if (len < 1)
        return NULL;

    #ifdef WEBUI_LOG
    printf("[User] webui_encode() -> Text: [%s]\n", str);
    #endif

    size_t buf_len = (((len + 2) / 3) * 4) + 8;
    char* buf = (char*)_webui_malloc(buf_len);

    int ret = mg_base64_encode((const unsigned char*)str, len, buf,&buf_len);

    if (ret > (-1)) {

        // Failed
        #ifdef WEBUI_LOG
        printf("[User] webui_encode() -> Failed (%d).\n", ret);
        #endif
        _webui_free_mem((void*)buf);
        return NULL;
    }

    #ifdef WEBUI_LOG
    printf("[User] webui_encode() -> Encoded: [%s]\n", buf);
    #endif

    // Success
    return buf;
}

char* webui_decode(const char* str) {

    #ifdef WEBUI_LOG
    printf("[User] webui_decode()\n");
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return NULL;

    size_t len = _webui_strlen(str);
    if (len < 1)
        return NULL;

    #ifdef WEBUI_LOG
    printf("[User] webui_decode() -> Encoded: [%s]\n", str);
    #endif

    size_t buf_len = (((len + 2) / 3) * 4) + 8;
    unsigned char* buf = (unsigned char*)_webui_malloc(buf_len);

    int ret = mg_base64_decode(str, len, buf,&buf_len);

    if (ret > (-1)) {

        // Failed
        #ifdef WEBUI_LOG
        printf("[User] webui_decode() -> Failed (%d).\n", ret);
        #endif
        _webui_free_mem((void*)buf);
        return NULL;
    }

    #ifdef WEBUI_LOG
    printf("[User] webui_decode() -> Decoded: [%s]\n", buf);
    #endif

    // Success
    return (char*)buf;
}

void webui_free(void * ptr) {

    #ifdef WEBUI_LOG
    printf("[User] webui_free([0x%p])\n", ptr);
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return;

    _webui_free_mem(ptr);
}

void webui_memcpy(void* dest, void* src, size_t count) {
    
    #ifdef WEBUI_LOG
    printf("[User] webui_memcpy()\n");
    printf("[User] webui_memcpy() -> Copying %zu bytes from [%p] to [%p]\n", count, src, dest);
    #endif

    // Initialization
    _webui_init();

    if ((dest != NULL) && (src != NULL) && (count > 0)) {
        memcpy(dest, src, count);
    }
}

void * webui_malloc(size_t size) {

    #ifdef WEBUI_LOG
    printf("[User] webui_malloc(%zu bytes)\n", size);
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return NULL;

    return _webui_malloc(size);
}

void webui_exit(void) {

    #ifdef WEBUI_LOG
    printf("[User] webui_exit()\n");
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return;

    // Close all windows
    for (size_t i = 1; i < WEBUI_MAX_IDS; i++) {
        if (_webui.wins[i] != NULL) {
            if (_webui_mutex_is_connected(_webui.wins[i], WEBUI_MUTEX_GET_STATUS)) {

                if (!_webui.wins[i]->webView) {

                    // Web browser

                    // Packet Protocol Format:
                    // [...]
                    // [CMD]

                    // Send the packet
                    _webui_send_all(
                        _webui.wins[i], 0, WEBUI_CMD_CLOSE, NULL, 0
                    );
                }
                else {

                    // WebView

                    // Stop WebView thread if any
                    if (_webui.wins[i]->webView) {
                        _webui.wins[i]->webView->stop = true;
                        _webui_webview_update(_webui.wins[i]);
                    }        
                }
            }
        }
    }

    // Stop all threads
    _webui_mutex_app_is_exit_now(WEBUI_MUTEX_SET_TRUE);

    // Let's give other threads more time to
    // safely exit and finish cleaning up.
    for (size_t i = 0; i < 4; i++) {
        _webui_sleep(500);
        if (_webui.servers < 1) { // TODO: Add mutex here
            // No more server threads are running
            break;
        }
    }

    // Fire the mutex condition for wait()
    _webui_condition_signal(&_webui.condition_wait);
    #ifdef __APPLE__
    _webui_macos_wv_stop();
    #endif
}

void webui_wait(void) {

    #ifdef WEBUI_LOG
    printf("[Loop] webui_wait()\n");
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return;

    if (_webui.startup_timeout > 0) {

        // Check if there is atleast one window (UI)
        // is running. Otherwise the mutex condition
        // signal will never come
        if (!_webui.ui) {

            #ifdef WEBUI_LOG
            printf("[Loop] webui_wait() -> No window is found. Stop\n");
            #endif
            return;
        }

        #ifdef WEBUI_LOG
        printf("[Loop] webui_wait() -> Waiting (Timeout in %zu seconds)\n", 
            _webui.startup_timeout);
        #endif

        // The mutex conditional signal will
        // be fired when no more UI (servers)
        // is running.
    } else {

        #ifdef WEBUI_LOG
        printf("[Loop] webui_wait() -> Infinite waiting\n");
        #endif

        // The mutex conditional signal will
        // be fired when `webui_exit()` is
        // called by the user.
    }

    // Main loop
    #ifdef _WIN32
        if (!_webui.is_webview) {
            // Windows Web browser main loop

            #ifdef WEBUI_LOG
            printf("[Loop] webui_wait() -> Windows web browser loop\n");
            #endif

            _webui.is_browser_main_run = true;
            _webui_mutex_lock(&_webui.mutex_wait);
            _webui_condition_wait(&_webui.condition_wait,&_webui.mutex_wait);
            _webui.is_browser_main_run = false;
        }
        else {
            // Windows WebView main loop

            #ifdef WEBUI_LOG
            printf("[Loop] webui_wait() -> Windows WebView loop\n");
            #endif

            _webui_mutex_lock(&_webui.mutex_wait);
            _webui_condition_wait(&_webui.condition_wait,&_webui.mutex_wait);
        }
    #elif __linux__
        if (!_webui.is_webview) {
            // Linux Web browser main loop

            #ifdef WEBUI_LOG
            printf("[Loop] webui_wait() -> Linux web browser loop\n");
            #endif

            _webui.is_browser_main_run = true;
            _webui_mutex_lock(&_webui.mutex_wait);
            _webui_condition_wait(&_webui.condition_wait,&_webui.mutex_wait);
            _webui.is_browser_main_run = false;
        }
        else {
            // Linux WebView main loop

            #ifdef WEBUI_LOG
            printf("[Loop] webui_wait() -> Linux WebView loop\n");
            #endif

            _webui.is_gtk_main_run = true;

            // GTK Run Application
            gtk_main();

            _webui.is_gtk_main_run = false;
        }
    #else
        if (!_webui.is_webview) {
            // macOS Web browser main loop

            #ifdef WEBUI_LOG
            printf("[Loop] webui_wait() -> macOS web browser loop\n");
            #endif

            _webui.is_browser_main_run = true;
            _webui_mutex_lock(&_webui.mutex_wait);
            _webui_condition_wait(&_webui.condition_wait,&_webui.mutex_wait);
            _webui.is_browser_main_run = false;
        }
        else {
            // macOS WebView main loop

            #ifdef WEBUI_LOG
            printf("[Loop] webui_wait() -> macOS WebView loop\n");
            #endif

            _webui.is_wkwebview_main_run = true;

            // WKWebView Run Application
            _webui_macos_wv_start();

            _webui.is_wkwebview_main_run = false;
        }
    #endif

    #ifdef WEBUI_LOG
    printf("[Loop] webui_wait() -> Cleaning\n");
    #endif

    // Clean
    #ifdef _WIN32
        if (!_webui.is_webview) {
            // Windows Web browser Clean

            // ...
        }
        else {
            // Windows WebView Clean

            PostQuitMessage(0);
            if (_webui.webview_cacheFolder) {
                _webui_delete_folder(_webui.webview_cacheFolder);
                _webui_free_mem((void*) _webui.webview_cacheFolder);
                _webui.webview_cacheFolder = NULL;
            }
            CoUninitialize();
            _webui_sleep(750);
        }
    #elif __linux__
        if (!_webui.is_webview) {
            // Linux Web browser Clean

            // ...
        }
        else {
            // Linux WebView Clean

            // Close all GTK windows if any
            for (size_t i = 1; i < WEBUI_MAX_IDS; i++) {
                if (_webui.wins[i] != NULL) {
                    if (_webui.wins[i]->webView) {
                        _webui.wins[i]->webView->stop = true;
                        _webui_webview_update(_webui.wins[i]);
                    }
                }
                // Process drawing events if any
                while (gtk_events_pending()) {
                    gtk_main_iteration_do(0);
                }
            }
            _webui_sleep(750);
            // Process drawing events if any
            while (gtk_events_pending()) {
                gtk_main_iteration_do(0);
            }
            _webui_wv_free();
        }
    #else
        if (!_webui.is_webview) {
            // macOS Web browser Clean

            // ...
        }
        else {
            // macOS WebView Clean

            _webui_sleep(750);
        }
    #endif

    #ifdef WEBUI_LOG
    printf("[Loop] webui_wait() -> Main loop exit successfully\n");
    #endif

    _webui_mutex_unlock(&_webui.mutex_wait);
}

void webui_set_timeout(size_t second) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_timeout([%zu])\n", second);
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return;

    if (second > WEBUI_MAX_TIMEOUT)
        second = WEBUI_MAX_TIMEOUT;

    _webui.startup_timeout = second;
}

void webui_set_runtime(size_t window, size_t runtime) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_runtime([%zu], [%zu])\n", window, runtime);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    if (runtime != Deno && runtime != NodeJS && runtime != Bun)
        win->runtime = None;
    else
        win->runtime = runtime;
}

void webui_set_browser_folder(const char* path) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_browser_folder([%s])\n", path);
    #endif

    // Initialization
    _webui_init();

    // Free existing custom path
    if (_webui.custom_browser_folder_path)
        _webui_free_mem((void*)_webui.custom_browser_folder_path);
    _webui.custom_browser_folder_path = NULL;

    // Set new custom path
    if (!_webui_is_empty(path)) {
        _webui.custom_browser_folder_path = _webui_str_dup(path);
    }
}

bool webui_set_root_folder(size_t window, const char* path) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_root_folder([%zu], [%s])\n", window, path);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[window];

    // Fix path
    char full_path[WEBUI_MAX_PATH] = {0};
    #if defined(_WIN32)
    // ...
    #else
    if ((path[0] != '.') && (path[0] != '/')) {
        WEBUI_SN_PRINTF_STATIC(full_path, sizeof(full_path), "./%s", path);
        path = full_path;
    }
    #endif
    
    if (win->server_running || 
        _webui_is_empty(path) || 
        (_webui_strlen(path) > WEBUI_MAX_PATH) ||
        !_webui_folder_exist(path)) {

        WEBUI_SN_PRINTF_DYN(win->server_root_path, WEBUI_MAX_PATH, "%s", WEBUI_DEFAULT_PATH);
        #ifdef WEBUI_LOG
        printf("[User] webui_set_root_folder() -> failed\n");
        #endif
        return false;
    }

    #ifdef WEBUI_LOG
    printf("[User] webui_set_root_folder() -> Success\n");
    #endif
    WEBUI_SN_PRINTF_DYN(win->server_root_path, WEBUI_MAX_PATH, "%s", path);
    return true;
}

bool webui_set_default_root_folder(const char* path) {

    #ifdef WEBUI_LOG
    printf("[User] webui_set_default_root_folder([%s])\n", path);
    #endif

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return false;

    if (_webui_is_empty(path) || (_webui_strlen(path) > WEBUI_MAX_PATH) || !_webui_folder_exist((char*)path)) {

        _webui.default_server_root_path[0] = '\0';
        #ifdef WEBUI_LOG
        printf("[User] webui_set_default_root_folder() -> failed\n");
        #endif
        return false;
    }

    #ifdef WEBUI_LOG
    printf("[User] webui_set_default_root_folder() -> Success\n");
    #endif
    WEBUI_SN_PRINTF_DYN(_webui.default_server_root_path, WEBUI_MAX_PATH, "%s", path);

    // Update all windows. This will works only
    // for non-running windows.
    for (size_t i = 1; i < WEBUI_MAX_IDS; i++) {
        if (_webui.wins[i] != NULL) {
            WEBUI_SN_PRINTF_DYN(_webui.wins[i]->server_root_path, WEBUI_MAX_PATH, 
                "%s", _webui.default_server_root_path);
        }
    }

    return true;
}

// -- Interface's Functions ----------------
const char* webui_interface_get_string_at(size_t window, size_t event_number, size_t index) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_get_string_at([%zu], [%zu], [%zu])\n", window, event_number, index);
    #endif

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return NULL;
    _webui_window_t* win = _webui.wins[window];

    // New Event (Wrapper)
    webui_event_t e;
    e.window = window;
    e.event_number = event_number;

    return webui_get_string_at(&e, index);
}

long long int webui_interface_get_int_at(size_t window, size_t event_number, size_t index) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_get_int_at([%zu], [%zu], [%zu])\n", window, event_number, index);
    #endif

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[window];

    // New Event (Wrapper)
    webui_event_t e;
    e.window = window;
    e.event_number = event_number;

    return webui_get_int_at(&e, index);
}

double webui_interface_get_float_at(size_t window, size_t event_number, size_t index) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_get_float_at([%zu], [%zu], [%zu])\n", window, event_number, index);
    #endif

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return ((double)(0.0));
    _webui_window_t* win = _webui.wins[window];

    // New Event (Wrapper)
    webui_event_t e;
    e.window = window;
    e.event_number = event_number;

    return webui_get_float_at(&e, index);
}

bool webui_interface_get_bool_at(size_t window, size_t event_number, size_t index) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_get_bool_at([%zu], [%zu], [%zu])\n", window, event_number, index);
    #endif

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[window];

    // New Event (Wrapper)
    webui_event_t e;
    e.window = window;
    e.event_number = event_number;

    return webui_get_bool_at(&e, index);
}

size_t webui_interface_get_size_at(size_t window, size_t event_number, size_t index) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_get_size_at([%zu], [%zu], [%zu])\n", window, event_number, index);
    #endif

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[window];

    // New Event (Wrapper)
    webui_event_t e;
    e.window = window;
    e.event_number = event_number;

    return webui_get_size_at(&e, index);
}

size_t webui_interface_bind(size_t window, const char* element, void(*func)(size_t, size_t, char* , size_t, size_t)) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_bind([%zu], [%s], [0x%p])\n", window, element, func);
    #endif

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[window];

    // Bind
    size_t cb_index = 0;
    if (_webui_is_empty(element)) {
        cb_index = webui_bind(window, "", _webui_interface_bind_handler_all);
    } else {
        cb_index = webui_bind(window, element, _webui_interface_bind_handler);
    }
    win->cb_interface[cb_index] = func;
    return cb_index;
}

void webui_interface_set_response(size_t window, size_t event_number, const char* response) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_set_response()\n");
    printf("[User] webui_interface_set_response() -> event_number %zu \n", event_number);
    printf("[User] webui_interface_set_response() -> Response [%s] \n", response);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[event_number];
    if (event_inf == NULL)
        return;

    // Free
    if (event_inf->response != NULL)
        _webui_free_mem((void*)event_inf->response);

    // Set the response
    size_t len = _webui_strlen(response);
    event_inf->response = (char*)_webui_malloc(len);
    WEBUI_STR_COPY_DYN(event_inf->response, len, response);

    // Async response
    if (_webui.config.asynchronous_response) {
        _webui_mutex_lock(&_webui.mutex_async_response);
        event_inf->done = true;
        _webui_mutex_unlock(&_webui.mutex_async_response);
    }

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_set_response() -> Internal buffer [%s] \n", event_inf->response);
    #endif
}

void webui_interface_set_response_file_handler(size_t window, const void* response, int length) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_set_response_file_handler()\n");
    printf("[User] webui_interface_set_response_file_handler() -> window #%zu\n", window);
    printf("[User] webui_interface_set_response_file_handler() -> Response %d bytes\n", length);
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Set the response
    win->file_handler_async_response = response;
    win->file_handler_async_len = length;

    // Async response
    if (_webui.config.asynchronous_response) {
        _webui_mutex_lock(&_webui.mutex_async_response);
        win->file_handler_async_done = true;
        _webui_mutex_unlock(&_webui.mutex_async_response);
    }
}

bool webui_interface_is_app_running(void) {

    #ifdef WEBUI_LOG
    // printf("[User] webui_interface_is_app_running()\n");
    #endif

    // Stop if already flagged
    static bool app_is_running = true;
    if (!app_is_running)
        return false;

    // Initialization
    _webui_init();
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS))
        return false;

    // Get app status
    if (_webui.startup_timeout > 0) {
        if (_webui.servers < 1)
            app_is_running = false;
    }

    #ifdef WEBUI_LOG
    if (!app_is_running)
        printf("[User] webui_interface_is_app_running() -> App Stopped\n");
    #endif

    return app_is_running;
}

size_t webui_interface_get_window_id(size_t window) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_get_window_id()\n");
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return 0;
    _webui_window_t* win = _webui.wins[window];

    return win->num;
}

bool webui_interface_show_client(size_t window, size_t event_number, const char* content) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_show_client()\n");
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[event_number];
    if (event_inf == NULL)
        return false;

    webui_event_t e;
    e.window = window;
    e.event_number = event_number;
    e.connection_id = event_inf->connection_id;

    return webui_show_client(&e, content);
}

void webui_interface_close_client(size_t window, size_t event_number) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_close_client()\n");
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[event_number];
    if (event_inf == NULL)
        return;

    webui_event_t e;
    e.window = window;
    e.event_number = event_number;
    e.connection_id = event_inf->connection_id;

    webui_close_client(&e);
}

void webui_interface_send_raw_client(size_t window, size_t event_number, const char* function, const void* raw, size_t size) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_send_raw_client()\n");
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[event_number];
    if (event_inf == NULL)
        return;

    webui_event_t e;
    e.window = window;
    e.event_number = event_number;
    e.connection_id = event_inf->connection_id;

    webui_send_raw_client(&e, function, raw, size);
}

void webui_interface_navigate_client(size_t window, size_t event_number, const char* url) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_navigate_client()\n");
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[event_number];
    if (event_inf == NULL)
        return;

    webui_event_t e;
    e.window = window;
    e.event_number = event_number;
    e.connection_id = event_inf->connection_id;

    webui_navigate_client(&e, url);
}

void webui_interface_run_client(size_t window, size_t event_number, const char* script) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_run_client()\n");
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return;
    _webui_window_t* win = _webui.wins[window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[event_number];
    if (event_inf == NULL)
        return;

    webui_event_t e;
    e.window = window;
    e.event_number = event_number;
    e.connection_id = event_inf->connection_id;

    webui_run_client(&e, script);
}

bool webui_interface_script_client(size_t window, size_t event_number, const char* script, size_t timeout, char* buffer, size_t buffer_length) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_script_client()\n");
    #endif

    // Initialization
    _webui_init();

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return false;
    _webui_window_t* win = _webui.wins[window];

    // Get event inf
    webui_event_inf_t* event_inf = win->events[event_number];
    if (event_inf == NULL)
        return false;

    webui_event_t e;
    e.window = window;
    e.event_number = event_number;
    e.connection_id = event_inf->connection_id;

    return webui_script_client(&e, script, timeout, buffer, buffer_length);
}

void* webui_interface_get_context(size_t window, size_t event_number) {

    #ifdef WEBUI_LOG
    printf("[User] webui_interface_get_context([%zu], [%zu])\n", window, event_number);
    #endif

    // Dereference
    if (_webui_mutex_app_is_exit_now(WEBUI_MUTEX_GET_STATUS) || _webui.wins[window] == NULL)
        return NULL;
    _webui_window_t* win = _webui.wins[window];

    // New Event (Wrapper)
    webui_event_t e;
    e.window = window;
    e.event_number = event_number;

    return webui_get_context(&e);
}
