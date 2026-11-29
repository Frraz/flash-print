#include "capture/WindowList.h"

#include <QGuiApplication>
#include <QScreen>

#ifdef FP_HAVE_XCB
#include <QtGui/qguiapplication_platform.h>
#include <xcb/xcb.h>
#include <cstdlib>
#include <cstring>
#endif

namespace WindowList {

#ifdef FP_HAVE_XCB
namespace {

xcb_atom_t atom(xcb_connection_t *c, const char *name)
{
    xcb_intern_atom_cookie_t cookie = xcb_intern_atom(c, 0, uint16_t(strlen(name)), name);
    xcb_intern_atom_reply_t *reply = xcb_intern_atom_reply(c, cookie, nullptr);
    if (!reply)
        return XCB_ATOM_NONE;
    const xcb_atom_t a = reply->atom;
    free(reply);
    return a;
}

QVector<QRect> x11Windows()
{
    QVector<QRect> result;
    auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11 || !x11->connection())
        return result;
    xcb_connection_t *c = x11->connection();
    const xcb_screen_t *screen = xcb_setup_roots_iterator(xcb_get_setup(c)).data;
    if (!screen)
        return result;

    const xcb_atom_t stacking = atom(c, "_NET_CLIENT_LIST_STACKING");
    const xcb_atom_t frameExtents = atom(c, "_NET_FRAME_EXTENTS");
    const xcb_atom_t wmState = atom(c, "_NET_WM_STATE");
    const xcb_atom_t hidden = atom(c, "_NET_WM_STATE_HIDDEN");

    xcb_get_property_reply_t *list = xcb_get_property_reply(
        c, xcb_get_property(c, 0, screen->root, stacking, XCB_ATOM_WINDOW, 0, 4096), nullptr);
    if (!list)
        return result;
    const int count = xcb_get_property_value_length(list) / int(sizeof(xcb_window_t));
    const auto *windows = static_cast<const xcb_window_t *>(xcb_get_property_value(list));

    const qreal dpr = qGuiApp->primaryScreen() ? qGuiApp->primaryScreen()->devicePixelRatio() : 1.0;
    for (int i = count - 1; i >= 0; --i) { // stacking order is bottom → top
        const xcb_window_t w = windows[i];

        bool isHidden = false;
        if (xcb_get_property_reply_t *st = xcb_get_property_reply(
                c, xcb_get_property(c, 0, w, wmState, XCB_ATOM_ATOM, 0, 32), nullptr)) {
            const auto *states = static_cast<const xcb_atom_t *>(xcb_get_property_value(st));
            const int n = xcb_get_property_value_length(st) / int(sizeof(xcb_atom_t));
            for (int k = 0; k < n; ++k)
                isHidden |= states[k] == hidden;
            free(st);
        }
        if (isHidden)
            continue;

        xcb_get_geometry_reply_t *geo = xcb_get_geometry_reply(c, xcb_get_geometry(c, w), nullptr);
        if (!geo)
            continue;
        xcb_translate_coordinates_reply_t *pos = xcb_translate_coordinates_reply(
            c, xcb_translate_coordinates(c, w, screen->root, 0, 0), nullptr);
        if (!pos) {
            free(geo);
            continue;
        }
        QRect r(pos->dst_x, pos->dst_y, geo->width, geo->height);
        free(pos);
        free(geo);

        // Include the window manager's decorations (title bar, borders).
        if (xcb_get_property_reply_t *fe = xcb_get_property_reply(
                c, xcb_get_property(c, 0, w, frameExtents, XCB_ATOM_CARDINAL, 0, 4), nullptr)) {
            if (xcb_get_property_value_length(fe) == 4 * int(sizeof(uint32_t))) {
                const auto *e = static_cast<const uint32_t *>(xcb_get_property_value(fe));
                r.adjust(-int(e[0]), -int(e[2]), int(e[1]), int(e[3]));
            }
            free(fe);
        }
        if (r.width() > 8 && r.height() > 8)
            result << QRect((QPointF(r.topLeft()) / dpr).toPoint(), (QSizeF(r.size()) / dpr).toSize());
    }
    free(list);
    return result;
}

} // namespace
#endif

bool supported()
{
#ifdef FP_HAVE_XCB
    return QGuiApplication::platformName() == QLatin1String("xcb");
#else
    return false;
#endif
}

QVector<QRect> visibleWindows()
{
#ifdef FP_HAVE_XCB
    if (supported())
        return x11Windows();
#endif
    return {};
}

bool transparencySupported()
{
#ifdef FP_HAVE_XCB
    auto *x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11 || !x11->connection())
        return true; // not X11
    xcb_connection_t *c = x11->connection();
    // A compositing manager owns the _NET_WM_CM_S<screen> selection.
    const xcb_atom_t cm = atom(c, "_NET_WM_CM_S0");
    if (cm == XCB_ATOM_NONE)
        return false;
    xcb_get_selection_owner_reply_t *reply = xcb_get_selection_owner_reply(c, xcb_get_selection_owner(c, cm), nullptr);
    const bool owned = reply && reply->owner != XCB_NONE;
    free(reply);
    return owned;
#else
    return true;
#endif
}

} // namespace WindowList
