#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#include <X11/extensions/Xfixes.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

#define ICON_SIZE 16
#define OFFSET_X  4
#define OFFSET_Y  3

typedef struct {
    GtkWidget *win;
    Display *dpy;
    GdkPixbuf *pix_us;
    GdkPixbuf *pix_ru;
    int grp;
    int active;
    double opacity;
    double cur_x;
    double cur_y;
    double target_x;
    double target_y;
    int has_pos;
    int tick_div;
} AppState;

static int is_ibeam_cursor(XFixesCursorImage *cur) {
    if (!cur) return 0;
    if (cur->name && cur->name[0] != '\0') {
        char buf[128];
        size_t i = 0;
        for (; cur->name[i] && i < sizeof(buf) - 1; i++) {
            buf[i] = (char)tolower((unsigned char)cur->name[i]);
        }
        buf[i] = '\0';
        if (strstr(buf, "xterm") || strstr(buf, "ibeam") ||
            strstr(buf, "beam")  || strstr(buf, "text")  ||
            strstr(buf, "caret")) {
            return 1;
        }
        return 0;
    }
    int w = (int)cur->width;
    int xhot = (int)cur->xhot;
    int yhot = (int)cur->yhot;
    if (xhot >= 3 && yhot >= 6 && (w <= 20 || abs((w / 2) - xhot) <= 3)) {
        return 1;
    }
    return 0;
}

static gboolean on_draw(GtkWidget *widget, cairo_t *cr, gpointer user_data) {
    (void)widget;
    AppState *st = (AppState *)user_data;
    cairo_set_operator(cr, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgba(cr, 0, 0, 0, 0);
    cairo_paint(cr);

    if (st->opacity <= 0.01) return FALSE;

    GdkPixbuf *pb = (st->grp == 0) ? st->pix_us : st->pix_ru;
    if (pb) {
        cairo_set_operator(cr, CAIRO_OPERATOR_OVER);
        gdk_cairo_set_source_pixbuf(cr, pb, 0, 0);
        cairo_paint_with_alpha(cr, st->opacity);
    }
    return FALSE;
}

static void on_realize(GtkWidget *widget, gpointer user_data) {
    (void)user_data;
    GdkWindow *gdk_win = gtk_widget_get_window(widget);
    if (gdk_win) {
        cairo_region_t *empty = cairo_region_create();
        gdk_window_input_shape_combine_region(gdk_win, empty, 0, 0);
        cairo_region_destroy(empty);
        gdk_window_set_override_redirect(gdk_win, TRUE);
    }
}

static gboolean on_tick(gpointer user_data) {
    AppState *st = (AppState *)user_data;

    /* Опрос X11 каждые ~90 мс (каждый 3-й тик по 30 мс) — нагрузка на CPU почти 0% */
    if (st->tick_div++ % 3 == 0) {
        if (!st->dpy) st->dpy = XOpenDisplay(NULL);
        if (st->dpy) {
            XkbStateRec xkb;
            memset(&xkb, 0, sizeof(xkb));
            if (XkbGetState(st->dpy, XkbUseCoreKbd, &xkb) == Success) {
                st->grp = (int)xkb.group;
            }
            XFixesCursorImage *cur = XFixesGetCursorImage(st->dpy);
            if (cur) {
                st->active = is_ibeam_cursor(cur);
                if (st->active) {
                    st->target_x = (double)cur->x + OFFSET_X;
                    st->target_y = (double)cur->y + OFFSET_Y;
                    if (!st->has_pos) {
                        st->cur_x = st->target_x;
                        st->cur_y = st->target_y;
                        st->has_pos = 1;
                    }
                }
                XFree(cur);
            } else {
                st->active = 0;
            }
        }
    }

    double target_op = st->active ? 1.0 : 0.0;
    if (fabs(st->opacity - target_op) > 0.01) {
        st->opacity += (target_op - st->opacity) * 0.35;
        if (fabs(st->opacity - target_op) <= 0.02) st->opacity = target_op;
    }

    if (st->opacity > 0.01) {
        st->cur_x += (st->target_x - st->cur_x) * 0.55;
        st->cur_y += (st->target_y - st->cur_y) * 0.55;
        if (!gtk_widget_get_visible(st->win)) {
            gtk_widget_show(st->win);
        }
        gtk_window_move(GTK_WINDOW(st->win), (int)round(st->cur_x), (int)round(st->cur_y));
        gtk_widget_queue_draw(st->win);
    } else {
        st->has_pos = 0;
        if (gtk_widget_get_visible(st->win)) {
            gtk_widget_hide(st->win);
        }
    }

    return G_SOURCE_CONTINUE;
}

static GdkPixbuf *load_flag(const char *rel_name) {
    const char *home = g_get_home_dir();
    char *p1 = g_build_filename(home, ".local", "share", "caret-flag", "icons", rel_name, NULL);
    GdkPixbuf *pb = gdk_pixbuf_new_from_file_at_scale(p1, ICON_SIZE, ICON_SIZE, TRUE, NULL);
    g_free(p1);
    if (!pb) {
        char *p2 = g_build_filename(home, "Projects", "caret-flag", "icons", rel_name, NULL);
        pb = gdk_pixbuf_new_from_file_at_scale(p2, ICON_SIZE, ICON_SIZE, TRUE, NULL);
        g_free(p2);
    }
    return pb;
}

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);

    AppState st;
    memset(&st, 0, sizeof(st));
    st.dpy = XOpenDisplay(NULL);
    st.pix_us = load_flag("us.png");
    st.pix_ru = load_flag("ru.png");

    st.win = gtk_window_new(GTK_WINDOW_POPUP);
    gtk_window_set_title(GTK_WINDOW(st.win), "caret-flag");
    gtk_window_set_decorated(GTK_WINDOW(st.win), FALSE);
    gtk_window_set_skip_taskbar_hint(GTK_WINDOW(st.win), TRUE);
    gtk_window_set_skip_pager_hint(GTK_WINDOW(st.win), TRUE);
    gtk_window_set_keep_above(GTK_WINDOW(st.win), TRUE);
    gtk_window_set_accept_focus(GTK_WINDOW(st.win), FALSE);
    gtk_widget_set_app_paintable(st.win, TRUE);
    gtk_widget_set_size_request(st.win, ICON_SIZE, ICON_SIZE);

    GdkScreen *scr = gtk_widget_get_screen(st.win);
    GdkVisual *vis = gdk_screen_get_rgba_visual(scr);
    if (vis) gtk_widget_set_visual(st.win, vis);

    g_signal_connect(st.win, "realize", G_CALLBACK(on_realize), &st);
    g_signal_connect(st.win, "draw", G_CALLBACK(on_draw), &st);

    g_timeout_add(30, on_tick, &st);
    gtk_main();

    if (st.dpy) XCloseDisplay(st.dpy);
    return 0;
}
