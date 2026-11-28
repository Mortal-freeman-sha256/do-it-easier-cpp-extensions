#include "../include/easyweb_extension_for_cpp"
#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
#include <filesystem>
#include <map>
#include <string>

namespace fs = std::filesystem;

namespace web {

struct TabItem {
    WebKitWebView *webview = nullptr;
    GtkWidget *tab_label = nullptr;
    bool loaded = false;
    std::string name;
};

struct BrowserWin {
    std::string id;
    GtkWidget *window = nullptr;
    GtkWidget *notebook = nullptr;
    GtkWidget *url_entry = nullptr;
    bool priv = false;
    bool show_tb = true;
    bool block_ads = true;
    std::string ua;
    std::string home_uri = "about:blank";
    std::map<std::string, TabItem> tabs;
    std::string active_tab = "Home";
    int tab_counter = 1;
};

static std::map<std::string, BrowserWin> windows;
static bool gtk_inited = false;

static void ensure_gtk() {
    if (!gtk_inited) {
        int argc = 0;
        char **argv = nullptr;
        gtk_init(&argc, &argv);
        gtk_inited = true;
    }
}

static std::string normalize_uri(const std::string& raw) {
    if (raw.empty() || raw == "about:blank") return "about:blank";
    if (raw.rfind("file://", 0) == 0 || raw.rfind("http://", 0) == 0 || raw.rfind("https://", 0) == 0) return raw;
    if (fs::exists(raw)) return "file://" + fs::weakly_canonical(fs::absolute(raw)).string();
    return "https://" + raw;
}

static WebKitWebView* current_webview(BrowserWin& bw) {
    int idx = gtk_notebook_get_current_page(GTK_NOTEBOOK(bw.notebook));
    if (idx < 0) return nullptr;
    GtkWidget *page = gtk_notebook_get_nth_page(GTK_NOTEBOOK(bw.notebook), idx);
    return page ? WEBKIT_WEB_VIEW(page) : nullptr;
}

static void apply_adblock(WebKitWebView *wv) {
    WebKitUserContentManager *ucm = webkit_web_view_get_user_content_manager(wv);
    const char *css_rules =
        "iframe[src*='ads'], iframe[src*='doubleclick'], .ad, .ads, .adsbygoogle, [id^='google_ads'] { display: none !important; }";
    WebKitUserStyleSheet *sheet = webkit_user_style_sheet_new(
        css_rules, WEBKIT_USER_CONTENT_INJECT_ALL_FRAMES, WEBKIT_USER_STYLE_LEVEL_USER, nullptr, nullptr);
    webkit_user_content_manager_add_style_sheet(ucm, sheet);
    webkit_user_style_sheet_unref(sheet);
}

static void on_load_changed(WebKitWebView *wv, WebKitLoadEvent event, gpointer user_data) {
    BrowserWin *bw = static_cast<BrowserWin*>(user_data);
    const gchar *uri = webkit_web_view_get_uri(wv);
    if (uri && bw->url_entry && current_webview(*bw) == wv) {
        gtk_entry_set_text(GTK_ENTRY(bw->url_entry), uri);
    }
    if (event == WEBKIT_LOAD_FINISHED) {
        for (auto& kv : bw->tabs) {
            if (kv.second.webview == wv) {
                kv.second.loaded = true;
                const gchar *title = webkit_web_view_get_title(wv);
                if (title && *title && kv.second.tab_label) {
                    std::string short_t(title);
                    if (short_t.size() > 22) short_t = short_t.substr(0, 20) + "..";
                    gtk_label_set_text(GTK_LABEL(kv.second.tab_label), short_t.c_str());
                }
            }
        }
    }
}

static void on_switch_page(GtkNotebook *, GtkWidget *page, guint, gpointer user_data) {
    BrowserWin *bw = static_cast<BrowserWin*>(user_data);
    WebKitWebView *wv = WEBKIT_WEB_VIEW(page);
    const gchar *uri = webkit_web_view_get_uri(wv);
    if (uri && bw->url_entry) gtk_entry_set_text(GTK_ENTRY(bw->url_entry), uri);
    for (auto& kv : bw->tabs) {
        if (kv.second.webview == wv) { bw->active_tab = kv.first; break; }
    }
}

static void on_close_tab_btn(GtkButton *btn, gpointer user_data) {
    BrowserWin *bw = static_cast<BrowserWin*>(user_data);
    GtkWidget *child = static_cast<GtkWidget*>(g_object_get_data(G_OBJECT(btn), "tab_child"));
    int idx = gtk_notebook_page_num(GTK_NOTEBOOK(bw->notebook), child);
    if (idx >= 0) gtk_notebook_remove_page(GTK_NOTEBOOK(bw->notebook), idx);
    for (auto it = bw->tabs.begin(); it != bw->tabs.end(); ++it) {
        if (GTK_WIDGET(it->second.webview) == child) { bw->tabs.erase(it); break; }
    }
    if (gtk_notebook_get_n_pages(GTK_NOTEBOOK(bw->notebook)) == 0) gtk_widget_destroy(bw->window);
}

static void on_nav_back(GtkWidget *, gpointer d) {
    WebKitWebView *wv = current_webview(*static_cast<BrowserWin*>(d));
    if (wv && webkit_web_view_can_go_back(wv)) webkit_web_view_go_back(wv);
}
static void on_nav_fwd(GtkWidget *, gpointer d) {
    WebKitWebView *wv = current_webview(*static_cast<BrowserWin*>(d));
    if (wv && webkit_web_view_can_go_forward(wv)) webkit_web_view_go_forward(wv);
}
static void on_nav_reload(GtkWidget *, gpointer d) {
    WebKitWebView *wv = current_webview(*static_cast<BrowserWin*>(d));
    if (wv) webkit_web_view_reload(wv);
}
static void on_nav_home(GtkWidget *, gpointer d) {
    BrowserWin *bw = static_cast<BrowserWin*>(d);
    WebKitWebView *wv = current_webview(*bw);
    if (wv) webkit_web_view_load_uri(wv, bw->home_uri.c_str());
}
static void on_nav_new_tab(GtkWidget *, gpointer d) {
    BrowserWin *bw = static_cast<BrowserWin*>(d);
    std::string tname = "Tab " + std::to_string(++bw->tab_counter);
    new_tab_impl(bw->id, tname, bw->home_uri, false, false);
}
static void on_url_activate(GtkEntry *entry, gpointer d) {
    BrowserWin *bw = static_cast<BrowserWin*>(d);
    WebKitWebView *wv = current_webview(*bw);
    if (!wv) return;
    std::string uri = normalize_uri(gtk_entry_get_text(entry));
    webkit_web_view_load_uri(wv, uri.c_str());
}

static void wait_tab_load(BrowserWin& bw, TabItem& item) {
    while (!item.loaded && gtk_widget_get_visible(bw.window)) {
        gtk_main_iteration_do(FALSE);
        g_usleep(10000);
    }
    for (int i = 0; i < 10; i++) {
        gtk_main_iteration_do(FALSE);
        g_usleep(10000);
    }
}

void new_tab_impl(const std::string& id, const std::string& tab_name, const std::string& target, bool is_file, bool is_raw_html) {
    auto it = windows.find(id);
    if (it == windows.end()) return;
    BrowserWin& bw = it->second;

    TabItem item;
    item.name = tab_name;
    if (bw.priv) {
        WebKitWebContext *ctx = webkit_web_context_new_ephemeral();
        item.webview = WEBKIT_WEB_VIEW(webkit_web_view_new_with_context(ctx));
    } else {
        item.webview = WEBKIT_WEB_VIEW(webkit_web_view_new());
    }

    if (!bw.ua.empty()) webkit_settings_set_user_agent(webkit_web_view_get_settings(item.webview), bw.ua.c_str());
    if (bw.block_ads) apply_adblock(item.webview);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    item.tab_label = gtk_label_new(tab_name.c_str());
    GtkWidget *close_btn = gtk_button_new_with_label("×");
    gtk_button_set_relief(GTK_BUTTON(close_btn), GTK_RELIEF_NONE);
    g_object_set_data(G_OBJECT(close_btn), "tab_child", GTK_WIDGET(item.webview));
    g_signal_connect(close_btn, "clicked", G_CALLBACK(on_close_tab_btn), &bw);

    gtk_box_pack_start(GTK_BOX(hbox), item.tab_label, TRUE, TRUE, 2);
    gtk_box_pack_start(GTK_BOX(hbox), close_btn, FALSE, FALSE, 0);
    gtk_widget_show_all(hbox);

    int page_idx = gtk_notebook_append_page(GTK_NOTEBOOK(bw.notebook), GTK_WIDGET(item.webview), hbox);
    gtk_widget_show_all(bw.window);
    gtk_notebook_set_current_page(GTK_NOTEBOOK(bw.notebook), page_idx);

    bw.tabs.insert_or_assign(tab_name, item);
    bw.active_tab = tab_name;
    TabItem& stored = bw.tabs.at(tab_name);
    g_signal_connect(stored.webview, "load-changed", G_CALLBACK(on_load_changed), &bw);

    if (is_raw_html) {
        webkit_web_view_load_html(stored.webview, target.c_str(), nullptr);
        wait_tab_load(bw, stored);
    } else if (!target.empty() && target != "about:blank") {
        webkit_web_view_load_uri(stored.webview, normalize_uri(target).c_str());
        wait_tab_load(bw, stored);
    }
}
void make_browser_impl(const std::string& id, int w, int h, bool priv, bool show_tb, bool block_ads, const std::string& h_file, const std::string& h_code) {
    ensure_gtk();
    BrowserWin bw;
    bw.id = id;
    bw.priv = priv;
    bw.show_tb = show_tb;
    bw.block_ads = block_ads;
    if (!h_file.empty()) bw.home_uri = normalize_uri(h_file);

    bw.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(bw.window), id.c_str());
    gtk_window_set_default_size(GTK_WINDOW(bw.window), w, h);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(bw.window), vbox);

    windows.insert_or_assign(id, bw);
    BrowserWin& stored_bw = windows.at(id);

    if (show_tb) {
        GtkWidget *tb = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
        gtk_container_set_border_width(GTK_CONTAINER(tb), 4);
        GtkWidget *b_back = gtk_button_new_with_label("←");
        GtkWidget *b_fwd = gtk_button_new_with_label("→");
        GtkWidget *b_rel = gtk_button_new_with_label("↻");
        GtkWidget *b_home = gtk_button_new_with_label("⌂");
        GtkWidget *b_new = gtk_button_new_with_label("+");
        stored_bw.url_entry = gtk_entry_new();
        gtk_entry_set_placeholder_text(GTK_ENTRY(stored_bw.url_entry), "Enter URL or path to .html file...");

        g_signal_connect(b_back, "clicked", G_CALLBACK(on_nav_back), &stored_bw);
        g_signal_connect(b_fwd, "clicked", G_CALLBACK(on_nav_fwd), &stored_bw);
        g_signal_connect(b_rel, "clicked", G_CALLBACK(on_nav_reload), &stored_bw);
        g_signal_connect(b_home, "clicked", G_CALLBACK(on_nav_home), &stored_bw);
        g_signal_connect(b_new, "clicked", G_CALLBACK(on_nav_new_tab), &stored_bw);
        g_signal_connect(stored_bw.url_entry, "activate", G_CALLBACK(on_url_activate), &stored_bw);

        gtk_box_pack_start(GTK_BOX(tb), b_back, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(tb), b_fwd, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(tb), b_rel, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(tb), b_home, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(tb), stored_bw.url_entry, TRUE, TRUE, 4);
        gtk_box_pack_start(GTK_BOX(tb), b_new, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(vbox), tb, FALSE, FALSE, 0);
    }

    stored_bw.notebook = gtk_notebook_new();
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(stored_bw.notebook), TRUE);
    gtk_box_pack_start(GTK_BOX(vbox), stored_bw.notebook, TRUE, TRUE, 0);

    g_signal_connect(stored_bw.notebook, "switch-page", G_CALLBACK(on_switch_page), &stored_bw);
    g_signal_connect(stored_bw.window, "destroy", G_CALLBACK(gtk_main_quit), nullptr);
    gtk_widget_show_all(stored_bw.window);

    if (!h_code.empty()) new_tab_impl(id, "Home", h_code, false, true);
    else if (!h_file.empty()) new_tab_impl(id, "Home", h_file, true, false);
    else new_tab_impl(id, "Home", "about:blank", false, false);
}

void switch_tab_impl(const std::string& id, const std::string& tab_name) {
    auto it = windows.find(id);
    if (it == windows.end()) return;
    auto tit = it->second.tabs.find(tab_name);
    if (tit == it->second.tabs.end()) return;
    int idx = gtk_notebook_page_num(GTK_NOTEBOOK(it->second.notebook), GTK_WIDGET(tit->second.webview));
    if (idx >= 0) {
        gtk_notebook_set_current_page(GTK_NOTEBOOK(it->second.notebook), idx);
        it->second.active_tab = tab_name;
    }
}

void close_tab_impl(const std::string& id, const std::string& tab_name) {
    auto it = windows.find(id);
    if (it == windows.end()) return;
    auto tit = it->second.tabs.find(tab_name);
    if (tit == it->second.tabs.end()) return;
    int idx = gtk_notebook_page_num(GTK_NOTEBOOK(it->second.notebook), GTK_WIDGET(tit->second.webview));
    if (idx >= 0) gtk_notebook_remove_page(GTK_NOTEBOOK(it->second.notebook), idx);
    it->second.tabs.erase(tit);
}

void set_user_agent_impl(const std::string& id, const std::string& ua) {
    auto it = windows.find(id);
    if (it == windows.end()) return;
    it->second.ua = ua;
    for (auto& kv : it->second.tabs) {
        webkit_settings_set_user_agent(webkit_web_view_get_settings(kv.second.webview), ua.c_str());
    }
}

void open_url_impl(const std::string& id, const std::string& target_url) {
    auto it = windows.find(id);
    if (it == windows.end()) return;
    auto tit = it->second.tabs.find(it->second.active_tab);
    if (tit == it->second.tabs.end()) return;
    tit->second.loaded = false;
    webkit_web_view_load_uri(tit->second.webview, normalize_uri(target_url).c_str());
    wait_tab_load(it->second, tit->second);
}

void open_file_impl(const std::string& id, const std::string& file_path) { open_url_impl(id, normalize_uri(file_path)); }
void go_back_impl(const std::string& id) { auto it = windows.find(id); if (it != windows.end()) on_nav_back(nullptr, &it->second); }
void go_forward_impl(const std::string& id) { auto it = windows.find(id); if (it != windows.end()) on_nav_fwd(nullptr, &it->second); }
void reload_impl(const std::string& id) { auto it = windows.find(id); if (it != windows.end()) on_nav_reload(nullptr, &it->second); }

void run_js_impl(const std::string& id, const std::string& tab_name, const std::string& code) {
    auto it = windows.find(id);
    if (it == windows.end()) return;
    std::string target_t = tab_name.empty() ? it->second.active_tab : tab_name;
    auto tit = it->second.tabs.find(target_t);
    if (tit != it->second.tabs.end()) {
        webkit_web_view_evaluate_javascript(tit->second.webview, code.c_str(), -1, nullptr, nullptr, nullptr, nullptr, nullptr);
    }
}

struct SnapData { std::string path; bool done = false; };
static void on_snapshot_ready(GObject *source, GAsyncResult *res, gpointer user_data) {
    SnapData *sd = static_cast<SnapData*>(user_data);
    GError *err = nullptr;
    cairo_surface_t *surface = webkit_web_view_get_snapshot_finish(WEBKIT_WEB_VIEW(source), res, &err);
    if (surface) { cairo_surface_write_to_png(surface, sd->path.c_str()); cairo_surface_destroy(surface); }
    if (err) g_error_free(err);
    sd->done = true;
}

void take_screenshot_impl(const std::string& id, const std::string& file_path) {
    auto it = windows.find(id);
    if (it == windows.end()) return;
    auto tit = it->second.tabs.find(it->second.active_tab);
    if (tit == it->second.tabs.end()) return;
    SnapData sd{file_path, false};
    webkit_web_view_get_snapshot(tit->second.webview, WEBKIT_SNAPSHOT_REGION_VISIBLE, WEBKIT_SNAPSHOT_OPTIONS_NONE, nullptr, on_snapshot_ready, &sd);
    while (!sd.done) { gtk_main_iteration_do(FALSE); g_usleep(10000); }
}

void kill_browser_impl(const std::string& id) {
    auto it = windows.find(id);
    if (it != windows.end()) { gtk_widget_destroy(it->second.window); windows.erase(it); }
}

void run_browser_loop() { if (gtk_inited) gtk_main(); }

}
