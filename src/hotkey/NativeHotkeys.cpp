#include "hotkey/NativeHotkeys.h"

#include <QCoreApplication>

#include "core/Accelerator.h"

#if defined(Q_OS_WIN)
#include <windows.h>
#elif defined(Q_OS_MACOS)
#include <Carbon/Carbon.h>
#endif

namespace {

#if defined(Q_OS_WIN)

UINT toVirtualKey(Qt::Key key)
{
    if (key >= Qt::Key_A && key <= Qt::Key_Z)
        return UINT('A' + (key - Qt::Key_A));
    if (key >= Qt::Key_0 && key <= Qt::Key_9)
        return UINT('0' + (key - Qt::Key_0));
    if (key >= Qt::Key_F1 && key <= Qt::Key_F24)
        return UINT(VK_F1 + (key - Qt::Key_F1));
    switch (key) {
    case Qt::Key_Print: return VK_SNAPSHOT;
    case Qt::Key_Space: return VK_SPACE;
    case Qt::Key_Insert: return VK_INSERT;
    case Qt::Key_Delete: return VK_DELETE;
    case Qt::Key_Home: return VK_HOME;
    case Qt::Key_End: return VK_END;
    case Qt::Key_PageUp: return VK_PRIOR;
    case Qt::Key_PageDown: return VK_NEXT;
    case Qt::Key_Left: return VK_LEFT;
    case Qt::Key_Right: return VK_RIGHT;
    case Qt::Key_Up: return VK_UP;
    case Qt::Key_Down: return VK_DOWN;
    case Qt::Key_Pause: return VK_PAUSE;
    case Qt::Key_ScrollLock: return VK_SCROLL;
    default: return 0;
    }
}

UINT toWinModifiers(Qt::KeyboardModifiers mods)
{
    UINT m = MOD_NOREPEAT;
    if (mods & Qt::ControlModifier) m |= MOD_CONTROL;
    if (mods & Qt::ShiftModifier) m |= MOD_SHIFT;
    if (mods & Qt::AltModifier) m |= MOD_ALT;
    if (mods & Qt::MetaModifier) m |= MOD_WIN;
    return m;
}

#elif defined(Q_OS_MACOS)

constexpr OSType kSignature = 'FlPr';
NativeHotkeys *g_instance = nullptr;
EventHandlerRef g_handler = nullptr;

OSStatus hotkeyHandler(EventHandlerCallRef, EventRef event, void *)
{
    EventHotKeyID hk;
    if (GetEventParameter(event, kEventParamDirectObject, typeEventHotKeyID, nullptr, sizeof(hk), nullptr, &hk) == noErr
        && hk.signature == kSignature && g_instance) {
        const int id = int(hk.id);
        QMetaObject::invokeMethod(g_instance, [id] { if (g_instance) g_instance->trigger(id); }, Qt::QueuedConnection);
    }
    return noErr;
}

UInt32 toMacKeyCode(Qt::Key key)
{
    static const UInt32 letters[] = {kVK_ANSI_A, kVK_ANSI_B, kVK_ANSI_C, kVK_ANSI_D, kVK_ANSI_E, kVK_ANSI_F, kVK_ANSI_G,
                                     kVK_ANSI_H, kVK_ANSI_I, kVK_ANSI_J, kVK_ANSI_K, kVK_ANSI_L, kVK_ANSI_M, kVK_ANSI_N,
                                     kVK_ANSI_O, kVK_ANSI_P, kVK_ANSI_Q, kVK_ANSI_R, kVK_ANSI_S, kVK_ANSI_T, kVK_ANSI_U,
                                     kVK_ANSI_V, kVK_ANSI_W, kVK_ANSI_X, kVK_ANSI_Y, kVK_ANSI_Z};
    static const UInt32 digits[] = {kVK_ANSI_0, kVK_ANSI_1, kVK_ANSI_2, kVK_ANSI_3, kVK_ANSI_4,
                                    kVK_ANSI_5, kVK_ANSI_6, kVK_ANSI_7, kVK_ANSI_8, kVK_ANSI_9};
    static const UInt32 fkeys[] = {kVK_F1, kVK_F2, kVK_F3, kVK_F4, kVK_F5, kVK_F6, kVK_F7, kVK_F8, kVK_F9, kVK_F10,
                                   kVK_F11, kVK_F12, kVK_F13, kVK_F14, kVK_F15, kVK_F16, kVK_F17, kVK_F18, kVK_F19, kVK_F20};
    if (key >= Qt::Key_A && key <= Qt::Key_Z)
        return letters[key - Qt::Key_A];
    if (key >= Qt::Key_0 && key <= Qt::Key_9)
        return digits[key - Qt::Key_0];
    if (key >= Qt::Key_F1 && key <= Qt::Key_F20)
        return fkeys[key - Qt::Key_F1];
    switch (key) {
    case Qt::Key_Print: return kVK_F13; // Macs have no Print Screen; F13 sits there on PC keyboards
    case Qt::Key_Space: return kVK_Space;
    case Qt::Key_Home: return kVK_Home;
    case Qt::Key_End: return kVK_End;
    case Qt::Key_PageUp: return kVK_PageUp;
    case Qt::Key_PageDown: return kVK_PageDown;
    case Qt::Key_Left: return kVK_LeftArrow;
    case Qt::Key_Right: return kVK_RightArrow;
    case Qt::Key_Up: return kVK_UpArrow;
    case Qt::Key_Down: return kVK_DownArrow;
    default: return UInt32(-1);
    }
}

UInt32 toMacModifiers(Qt::KeyboardModifiers mods)
{
    // On macOS Qt maps ⌘ to ControlModifier and ⌃ to MetaModifier.
    UInt32 m = 0;
    if (mods & Qt::ControlModifier) m |= cmdKey;
    if (mods & Qt::ShiftModifier) m |= shiftKey;
    if (mods & Qt::AltModifier) m |= optionKey;
    if (mods & Qt::MetaModifier) m |= controlKey;
    return m;
}

#endif

} // namespace

NativeHotkeys::NativeHotkeys(QObject *parent)
    : QObject(parent)
{
#if defined(Q_OS_MACOS)
    g_instance = this;
    if (!g_handler) {
        EventTypeSpec spec{kEventClassKeyboard, kEventHotKeyPressed};
        InstallApplicationEventHandler(&hotkeyHandler, 1, &spec, nullptr, &g_handler);
    }
#endif
}

NativeHotkeys::~NativeHotkeys()
{
    clear();
#if defined(Q_OS_MACOS)
    g_instance = nullptr;
#endif
    if (m_filterInstalled && QCoreApplication::instance())
        QCoreApplication::instance()->removeNativeEventFilter(this);
}

bool NativeHotkeys::supported()
{
#if defined(Q_OS_WIN) || defined(Q_OS_MACOS)
    return true;
#else
    return false;
#endif
}

QStringList NativeHotkeys::setHotkeys(const QVector<Entry> &entries)
{
    clear();
    QStringList failed;
#if defined(Q_OS_WIN)
    if (!m_filterInstalled) {
        QCoreApplication::instance()->installNativeEventFilter(this);
        m_filterInstalled = true;
    }
    for (const Entry &e : entries) {
        const fp::KeyCombo combo = fp::parseKeyCombo(e.portable);
        const UINT vk = combo.isValid() ? toVirtualKey(combo.key) : 0;
        if (!vk) {
            if (!e.portable.isEmpty())
                failed << e.portable;
            continue;
        }
        if (RegisterHotKey(nullptr, e.id, toWinModifiers(combo.modifiers), vk))
            m_registered << e.id;
        else
            failed << e.portable;
    }
#elif defined(Q_OS_MACOS)
    for (const Entry &e : entries) {
        const fp::KeyCombo combo = fp::parseKeyCombo(e.portable);
        const UInt32 code = combo.isValid() ? toMacKeyCode(combo.key) : UInt32(-1);
        if (code == UInt32(-1)) {
            if (!e.portable.isEmpty())
                failed << e.portable;
            continue;
        }
        EventHotKeyRef ref = nullptr;
        const EventHotKeyID hkId{kSignature, UInt32(e.id)};
        if (RegisterEventHotKey(code, toMacModifiers(combo.modifiers), hkId, GetApplicationEventTarget(), 0, &ref) == noErr)
            m_refs << ref;
        else
            failed << e.portable;
    }
#else
    Q_UNUSED(entries)
#endif
    return failed;
}

void NativeHotkeys::clear()
{
#if defined(Q_OS_WIN)
    for (int id : std::as_const(m_registered))
        UnregisterHotKey(nullptr, id);
#elif defined(Q_OS_MACOS)
    for (void *ref : std::as_const(m_refs))
        UnregisterEventHotKey(static_cast<EventHotKeyRef>(ref));
#endif
    m_registered.clear();
    m_refs.clear();
}

bool NativeHotkeys::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result)
{
#if defined(Q_OS_WIN)
    if (eventType == "windows_generic_MSG") {
        const MSG *msg = static_cast<const MSG *>(message);
        if (msg->message == WM_HOTKEY && m_registered.contains(int(msg->wParam))) {
            emit activated(int(msg->wParam));
            if (result)
                *result = 0;
            return true;
        }
    }
#else
    Q_UNUSED(eventType)
    Q_UNUSED(message)
    Q_UNUSED(result)
#endif
    return false;
}
