#include "app/Application.h"

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QQuickItem>
#include <QQuickView>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QWindow>

#include "app/AppIcon.h"
#include "app/GnomeShortcut.h"
#include "app/Settings.h"
#include "app/SingleInstance.h"
#include "app/Translator.h"
#include "capture/ScreenCapture.h"
#include "capture/WindowList.h"
#include "core/FileNames.h"
#include "editor/EditorItem.h"
#include "hotkey/NativeHotkeys.h"

// Serves the thumbnail shown in the "Copied" toast.
class ToastImageProvider : public QQuickImageProvider
{
public:
    ToastImageProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}
    void setImage(const QImage &img) { m_image = img; }
    QImage requestImage(const QString &, QSize *size, const QSize &requested) override
    {
        QImage img = m_image;
        if (requested.isValid() && !img.isNull())
            img = img.scaled(requested, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        if (size)
            *size = img.size();
        return img;
    }

private:
    QImage m_image;
};

CaptureMode captureModeFromString(const QString &mode)
{
    if (mode == QLatin1String("full") || mode == QLatin1String("screen"))
        return CaptureMode::FullScreen;
    if (mode == QLatin1String("window"))
        return CaptureMode::Window;
    return CaptureMode::Area;
}

QString captureModeToString(CaptureMode mode)
{
    switch (mode) {
    case CaptureMode::FullScreen: return QStringLiteral("full");
    case CaptureMode::Window: return QStringLiteral("window");
    case CaptureMode::Area: break;
    }
    return QStringLiteral("area");
}

Application::Application(QObject *parent)
    : QObject(parent)
    , m_engine(new QQmlEngine(this))
    , m_capture(new ScreenCapture(this))
    , m_instance(new SingleInstance(this))
    , m_translator(new Translator(this))
    , m_hotkeys(new NativeHotkeys(this))
{
    connect(m_hotkeys, &NativeHotkeys::activated, this, [this](int id) { capture(CaptureMode(id)); });
    m_toastImages = new ToastImageProvider;
    m_engine->addImageProvider(QStringLiteral("capture"), m_toastImages); // engine takes ownership
    m_translator->setEngine(m_engine);

    connect(m_capture, &ScreenCapture::captured, this, &Application::onCaptured);
    connect(m_capture, &ScreenCapture::failed, this, &Application::onCaptureFailed);
    connect(m_capture, &ScreenCapture::permissionDenied, this, &Application::onPermissionDenied);
    connect(m_instance, &SingleInstance::messageReceived, this, &Application::handleMessage);
    connect(m_translator, &Translator::languageApplied, this, &Application::retranslateTray);

    m_shortcutTimer = new QTimer(this);
    m_shortcutTimer->setSingleShot(true);
    m_shortcutTimer->setInterval(400);
    connect(m_shortcutTimer, &QTimer::timeout, this, &Application::applyShortcuts);
    connect(Settings::instance(), &Settings::shortcutsChanged, m_shortcutTimer, qOverload<>(&QTimer::start));
    connect(Settings::instance(), &Settings::settingsWindowRequested, this, &Application::openSettings);

    m_toastTimer = new QTimer(this);
    m_toastTimer->setSingleShot(true);
    connect(m_toastTimer, &QTimer::timeout, this, [this] {
        if (m_toast)
            m_toast->hide();
    });

    auto markDirty = [this] { m_overlaysDirty = true; };
    connect(qApp, &QGuiApplication::screenAdded, this, markDirty);
    connect(qApp, &QGuiApplication::screenRemoved, this, markDirty);
}

Application::~Application()
{
    destroyOverlays();
    delete m_toast;
    delete m_settingsWindow;
    delete m_menu;
}

bool Application::init()
{
    if (!m_instance->listen()) {
        qWarning("Flash Print: could not open the single-instance socket");
        return false;
    }
    m_translator->apply();
    buildTray();

    // Users coming from v0.1 had a single GNOME shortcut: carry it over.
    QSettings s;
    if (!s.contains(QStringLiteral("shortcuts/enabled")) && GnomeShortcut::isGnome() && GnomeShortcut::isInstalled())
        Settings::instance()->setShortcutsEnabled(true);

    // Native hotkeys (Windows/macOS) live only as long as the process.
    if (!GnomeShortcut::isGnome() && NativeHotkeys::supported())
        m_shortcutTimer->start();

    // Build the overlay windows up front so the first capture is instant.
    QTimer::singleShot(0, this, &Application::ensureOverlays);
    return true;
}

void Application::handleMessage(const QString &message)
{
    const QStringList parts = message.split(QLatin1Char('\t'));
    const QString command = parts.value(0);
    if (command == QLatin1String("quit"))
        qApp->quit();
    else if (command == QLatin1String("settings"))
        openSettings();
    else if (command == QLatin1String("capture"))
        capture(captureModeFromString(parts.value(1)), parts.value(2));
}

// ---------------------------------------------------------------------------
// Tray
// ---------------------------------------------------------------------------

void Application::buildTray()
{
    m_menu = new QMenu;
    auto later = [this](CaptureMode mode) {
        // Let the menu close before the screen is grabbed.
        return [this, mode] { QTimer::singleShot(300, this, [this, mode] { capture(mode); }); };
    };
    m_actArea = m_menu->addAction(QString());
    connect(m_actArea, &QAction::triggered, this, later(CaptureMode::Area));
    m_actFull = m_menu->addAction(QString());
    connect(m_actFull, &QAction::triggered, this, later(CaptureMode::FullScreen));
    m_actWindow = m_menu->addAction(QString());
    connect(m_actWindow, &QAction::triggered, this, later(CaptureMode::Window));
    m_menu->addSeparator();
    m_actSettings = m_menu->addAction(QString());
    connect(m_actSettings, &QAction::triggered, this, &Application::openSettings);
    m_actAbout = m_menu->addAction(QString());
    connect(m_actAbout, &QAction::triggered, this, [this] {
        openSettings();
        if (m_settingsWindow)
            QMetaObject::invokeMethod(m_settingsWindow, "showPage", Q_ARG(QVariant, QVariant(3)));
    });
    m_menu->addSeparator();
    m_actQuit = m_menu->addAction(QString());
    connect(m_actQuit, &QAction::triggered, qApp, &QCoreApplication::quit);

    m_tray = new QSystemTrayIcon(fp::appIcon(), this);
    m_tray->setContextMenu(m_menu);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            QTimer::singleShot(250, this, [this] { capture(CaptureMode::Area); });
    });
    retranslateTray();
    m_tray->show();
}

void Application::retranslateTray()
{
    if (!m_menu)
        return;
    m_actArea->setText(tr("Capture area"));
    m_actFull->setText(tr("Capture full screen"));
    m_actWindow->setText(tr("Capture window"));
    m_actSettings->setText(tr("Settings…"));
    m_actAbout->setText(tr("About Flash Print"));
    m_actQuit->setText(tr("Quit"));
    m_tray->setToolTip(tr("Flash Print — press Print Screen to capture"));
}

void Application::welcome()
{
    QSettings s;
    if (s.value(QStringLiteral("firstRun/done"), false).toBool())
        return;
    s.setValue(QStringLiteral("firstRun/done"), true);

    QMessageBox box;
    box.setWindowTitle(tr("Welcome to Flash Print"));
    box.setIconPixmap(QPixmap::fromImage(fp::appIconImage(64)));
    box.setText(tr("<b>Flash Print is ready.</b>"));
    QCheckBox *autostart = new QCheckBox(tr("Start Flash Print when I log in"));
    autostart->setChecked(true);
    box.setCheckBox(autostart);

    if (GnomeShortcut::isGnome() || NativeHotkeys::supported()) {
        QString text = tr("Use <b>Print Screen</b> to select an area, <b>Shift+Print Screen</b> to copy the "
                          "whole screen and <b>Alt+Print Screen</b> for a window?");
        if (GnomeShortcut::isGnome())
            text += QStringLiteral("<br><br>") + tr("This replaces GNOME's built-in screenshot keys.");
        text += QStringLiteral(" ") + tr("You can change or undo it any time in Settings.");
        box.setInformativeText(text);
        box.setStandardButtons(QMessageBox::Yes | QMessageBox::No);
        box.button(QMessageBox::Yes)->setText(tr("Use these keys"));
        box.button(QMessageBox::No)->setText(tr("Not now"));
        box.setDefaultButton(QMessageBox::Yes);
        if (box.exec() == QMessageBox::Yes)
            Settings::instance()->setShortcutsEnabled(true);
    } else {
        box.setInformativeText(tr("Open Settings from the tray icon to set up keyboard shortcuts."));
        box.exec();
    }
    Settings::instance()->setStartAtLogin(autostart->isChecked());

    // Ask for the screen capture permission now, while we can hold focus,
    // rather than on the first Print Screen press.
    if (!ScreenCapture::hasPermission())
        QTimer::singleShot(200, this, [this] { requestPermission(false); });
}

void Application::applyShortcuts()
{
    Settings *s = Settings::instance();
    QString error;
    bool ok = true;

    if (GnomeShortcut::isGnome()) {
        if (s->shortcutsEnabled()) {
            const QString exe = QCoreApplication::applicationFilePath();
            auto cmd = [&](const char *mode) { return QStringLiteral("\"%1\" --capture %2").arg(exe, QLatin1String(mode)); };
            ok = GnomeShortcut::apply({{QStringLiteral("area"), QStringLiteral("Flash Print — area"), cmd("area"), s->shortcutArea()},
                                       {QStringLiteral("full"), QStringLiteral("Flash Print — full screen"), cmd("full"), s->shortcutFull()},
                                       {QStringLiteral("window"), QStringLiteral("Flash Print — window"), cmd("window"), s->shortcutWindow()}},
                                      &error);
        } else {
            ok = !GnomeShortcut::isInstalled() || GnomeShortcut::removeAll(&error);
        }
    } else if (NativeHotkeys::supported()) {
        if (s->shortcutsEnabled()) {
            const QStringList failed = m_hotkeys->setHotkeys({{int(CaptureMode::Area), s->shortcutArea()},
                                                               {int(CaptureMode::FullScreen), s->shortcutFull()},
                                                               {int(CaptureMode::Window), s->shortcutWindow()}});
            if (!failed.isEmpty()) {
                ok = false;
                error = tr("already used by another app: %1").arg(failed.join(QStringLiteral(", ")));
            }
        } else {
            m_hotkeys->clear();
        }
    }
    if (!ok)
        notify(tr("Could not update the keyboard shortcuts: %1").arg(error));
}

void Application::openSettings()
{
    if (m_active)
        hideOverlays();
    if (!m_settingsWindow) {
        QQmlComponent component(m_engine, QStringLiteral("FlashPrint"), QStringLiteral("SettingsWindow"));
        QObject *obj = component.create();
        m_settingsWindow = qobject_cast<QQuickWindow *>(obj);
        if (!m_settingsWindow) {
            qWarning("%s", qPrintable(component.errorString()));
            delete obj;
            return;
        }
        m_settingsWindow->setIcon(fp::appIcon());
    }
    m_settingsWindow->show();
    m_settingsWindow->raise();
    m_settingsWindow->requestActivate();
}

// ---------------------------------------------------------------------------
// Overlay windows
// ---------------------------------------------------------------------------

void Application::ensureOverlays()
{
    if (m_overlaysDirty && !m_active)
        destroyOverlays();
    m_overlaysDirty = false;
    if (!m_views.isEmpty())
        return;

    const QList<QScreen *> screens = QGuiApplication::screens();
    for (QScreen *screen : screens) {
        auto *view = new QQuickView(m_engine, nullptr);
        view->setTitle(QStringLiteral("Flash Print"));
        view->setIcon(fp::appIcon());
        view->setFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
        view->setColor(Qt::black);
        view->setResizeMode(QQuickView::SizeRootObjectToView);
        view->setScreen(screen);
        view->setGeometry(screen->geometry());
        view->loadFromModule(QStringLiteral("FlashPrint"), QStringLiteral("Overlay"));
        if (view->status() != QQuickView::Ready || !view->rootObject()) {
            for (const auto &err : view->errors())
                qWarning("%s", qPrintable(err.toString()));
            delete view;
            continue;
        }
        auto *editor = view->rootObject()->findChild<EditorItem *>(QStringLiteral("editor"));
        if (!editor) {
            delete view;
            continue;
        }
        connect(editor, &EditorItem::copyRequested, this, [this, editor] { copyResult(editor); });
        connect(editor, &EditorItem::saveRequested, this, [this, editor, view] { saveResult(editor, view); });
        connect(editor, &EditorItem::closeRequested, this, &Application::hideOverlays);
        connect(editor, &EditorItem::settingsRequested, this, &Application::openSettings);
        connect(editor, &EditorItem::selectionStarted, this, [this, editor] {
            // Only one screen holds a selection at a time.
            for (EditorItem *other : std::as_const(m_editors)) {
                if (other != editor)
                    other->clearSelection();
            }
        });
        m_views << view;
        m_editors << editor;
    }
}

void Application::destroyOverlays()
{
    qDeleteAll(m_views);
    m_views.clear();
    m_editors.clear();
}

void Application::capture(CaptureMode mode, const QString &activationToken)
{
    if (m_active || m_capture->inProgress())
        return;
    m_mode = mode;
    m_activationToken = activationToken;
    // Wayland can't list windows: the system picker handles window captures.
    const bool systemPicker = mode == CaptureMode::Window && ScreenCapture::usePortal();
    m_capture->grab(systemPicker);
}

void Application::onCaptured(const QImage &image)
{
    if (m_permissionTest) {
        // Permission granted. The test image shows our prompt, so discard it
        // and take the capture the user actually asked for.
        m_permissionTest = false;
        const bool resume = m_resumeAfterPermission;
        closePermissionPrompt();
        if (resume)
            QTimer::singleShot(450, this, [this] { capture(m_mode); });
        else
            notify(tr("Flash Print can now capture the screen."));
        return;
    }
    // Window captures on Wayland come back already cropped by the system picker.
    // Elsewhere they open the editor (X11 highlights the window under the cursor).
    const bool instant = m_mode == CaptureMode::FullScreen
                         || (m_mode == CaptureMode::Window && ScreenCapture::usePortal());
    if (instant)
        instantOutput(image);
    else
        showOverlays(image);
}

void Application::showOverlays(const QImage &image)
{
    ensureOverlays();
    if (m_views.isEmpty()) {
        notify(tr("Could not open the capture window."));
        return;
    }

    QRect virt;
    for (QQuickView *v : std::as_const(m_views))
        virt |= v->screen()->geometry();
    const qreal scale = image.width() / qreal(qMax(1, virt.width()));
    const QVector<QRect> windows = WindowList::visibleWindows();

    if (!m_activationToken.isEmpty())
        qputenv("XDG_ACTIVATION_TOKEN", m_activationToken.toUtf8());

    m_active = true;
    for (int i = 0; i < m_views.size(); ++i) {
        QQuickView *view = m_views[i];
        const QRect g = view->screen()->geometry();
        const QRect src(qRound((g.x() - virt.x()) * scale), qRound((g.y() - virt.y()) * scale),
                        qRound(g.width() * scale), qRound(g.height() * scale));
        m_editors[i]->setScreenImage(image.copy(src));
        m_editors[i]->reset();
        QVector<QRect> local;
        for (const QRect &w : windows)
            local << w.translated(-g.topLeft());
        m_editors[i]->setWindowRects(local);
        view->setGeometry(g);
        view->showFullScreen();
        view->raise();
    }
    QQuickView *focusView = m_views.first();
    for (QQuickView *v : std::as_const(m_views)) {
        if (v->screen()->geometry().contains(QCursor::pos()))
            focusView = v;
    }
    focusView->requestActivate();
    m_activationToken.clear();
}

void Application::onPermissionDenied()
{
    if (m_permissionTest || m_permissionWindow) {
        m_permissionTest = false;
        if (m_permissionWindow) {
            m_permissionWindow->setProperty("phase", QStringLiteral("denied"));
            m_permissionWindow->requestActivate();
        }
        return;
    }
    requestPermission(true);
}

void Application::requestPermission(bool resumeCapture)
{
    m_resumeAfterPermission = resumeCapture;
    if (!m_permissionWindow) {
        QQmlComponent component(m_engine, QStringLiteral("FlashPrint"), QStringLiteral("PermissionPrompt"));
        m_permissionWindow = qobject_cast<QQuickWindow *>(component.create());
        if (!m_permissionWindow) {
            qWarning("%s", qPrintable(component.errorString()));
            notify(tr("Could not capture the screen: %1").arg(tr("Screen capture permission was denied.")));
            return;
        }
        m_permissionWindow->setIcon(fp::appIcon());
        connect(m_permissionWindow, SIGNAL(allowRequested()), this, SLOT(onPermissionAllowRequested()));
        connect(m_permissionWindow, SIGNAL(dismissed()), this, SLOT(onPermissionDismissed()));
    }
    m_permissionWindow->setProperty("phase", QStringLiteral("ask"));
    if (!m_activationToken.isEmpty()) {
        qputenv("XDG_ACTIVATION_TOKEN", m_activationToken.toUtf8());
        m_activationToken.clear();
    }
    m_permissionWindow->show();
    m_permissionWindow->raise();
    m_permissionWindow->requestActivate();
}

void Application::onPermissionAllowRequested()
{
    // Our window has focus now, so the portal is allowed to show its dialog.
    m_permissionTest = true;
    m_capture->grab(false);
}

void Application::onPermissionDismissed()
{
    m_permissionTest = false;
    m_resumeAfterPermission = false;
    if (m_permissionWindow)
        m_permissionWindow->deleteLater();
}

void Application::closePermissionPrompt()
{
    m_resumeAfterPermission = false;
    if (m_permissionWindow) {
        QQuickWindow *w = m_permissionWindow;
        m_permissionWindow.clear();
        w->hide();
        w->deleteLater();
    }
}

void Application::onCaptureFailed(const QString &reason, bool cancelled)
{
    if (m_permissionTest) {
        m_permissionTest = false;
        if (m_permissionWindow)
            m_permissionWindow->setProperty("phase", QStringLiteral("denied"));
        return;
    }
    if (!cancelled)
        notify(tr("Could not capture the screen: %1").arg(reason));
}

void Application::hideOverlays()
{
    for (QQuickView *v : std::as_const(m_views))
        v->hide();
    for (EditorItem *e : std::as_const(m_editors)) {
        e->reset();
        e->clearScreenImage(); // keep idle memory low
    }
    m_active = false;
    if (m_overlaysDirty)
        QTimer::singleShot(0, this, &Application::ensureOverlays);
}

// ---------------------------------------------------------------------------
// Output
// ---------------------------------------------------------------------------

void Application::instantOutput(const QImage &image)
{
    const int action = Settings::instance()->instantAction();
    const bool copy = action == Settings::CopyAction || action == Settings::CopyAndSaveAction;
    const bool save = action == Settings::SaveAction || action == Settings::CopyAndSaveAction;

    QString savedPath;
    if (save && !saveToFolder(image, &savedPath)) {
        notify(tr("Could not save the screenshot to %1").arg(Settings::instance()->saveFolder()));
        return;
    }
    QString message;
    if (copy && save)
        message = tr("Copied and saved");
    else if (copy)
        message = tr("Copied to clipboard");
    else
        message = tr("Saved");
    showToast(image, message, save ? QFileInfo(savedPath).fileName() : QString(), copy);
}

void Application::showToast(const QImage &image, const QString &message, const QString &detail, bool copyOnActivate)
{
    if (!m_toast) {
        m_toast = new QQuickView(m_engine, nullptr);
        QSurfaceFormat format = m_toast->format();
        format.setAlphaBufferSize(8);
        m_toast->setFormat(format);
        m_toast->setColor(Qt::transparent);
        m_toast->setFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus);
        m_toast->setTitle(QStringLiteral("Flash Print"));
        m_toast->setResizeMode(QQuickView::SizeViewToRootObject);
        m_toast->loadFromModule(QStringLiteral("FlashPrint"), QStringLiteral("CaptureToast"));
        // Wayland only lets a client set the clipboard while it has focus,
        // so the copy happens as soon as the toast is active.
        connect(m_toast, &QWindow::activeChanged, this, [this] {
            if (m_toast->isActive() && !m_pendingClipboard.isNull()) {
                QGuiApplication::clipboard()->setImage(m_pendingClipboard);
                m_pendingClipboard = QImage();
            }
        });
        connect(m_toast, &QWindow::visibleChanged, this, [this](bool visible) {
            if (!visible && !m_pendingClipboard.isNull()) { // never got focus
                QGuiApplication::clipboard()->setImage(m_pendingClipboard);
                m_pendingClipboard = QImage();
            }
        });
    }
    if (copyOnActivate) {
        m_toast->setFlag(Qt::WindowDoesNotAcceptFocus, false);
        m_pendingClipboard = image;
        if (!Settings::instance()->isWayland()) { // X11 / Windows / macOS: no focus needed
            QGuiApplication::clipboard()->setImage(image);
            m_pendingClipboard = QImage();
        }
    }
    m_toastImages->setImage(image);
    if (QQuickItem *root = m_toast->rootObject()) {
        root->setProperty("message", message);
        root->setProperty("detail", detail);
        root->setProperty("imageRevision", root->property("imageRevision").toInt() + 1);
    }
    if (!m_activationToken.isEmpty()) {
        qputenv("XDG_ACTIVATION_TOKEN", m_activationToken.toUtf8());
        m_activationToken.clear();
    }
    if (QScreen *screen = QGuiApplication::primaryScreen()) {
        const QRect g = screen->availableGeometry();
        m_toast->setPosition(g.right() - m_toast->width() - 24, g.bottom() - m_toast->height() - 24);
    }
    m_toast->show();
    m_toast->raise();
    m_toast->requestActivate();
    m_toastTimer->start(1900);
}

bool Application::writeImage(const QImage &img, const QString &path) const
{
    const QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix == QLatin1String("jpg") || suffix == QLatin1String("jpeg")) {
        QImage flat(img.size(), QImage::Format_RGB32);
        flat.fill(Qt::white);
        QPainter p(&flat);
        p.drawImage(0, 0, img);
        p.end();
        return flat.save(path, "JPG", Settings::instance()->jpgQuality());
    }
    return img.save(path, "PNG");
}

bool Application::saveToFolder(const QImage &image, QString *savedPath)
{
    Settings *s = Settings::instance();
    const QString folder = s->saveFolder();
    QDir().mkpath(folder);
    const QString base = fp::fileNameFromPattern(s->fileNamePattern());
    QString path = QDir(folder).filePath(base + QLatin1Char('.') + s->fileExtension());
    for (int n = 2; QFile::exists(path); ++n)
        path = QDir(folder).filePath(QStringLiteral("%1 (%2).%3").arg(base).arg(n).arg(s->fileExtension()));
    if (!writeImage(image, path))
        return false;
    if (savedPath)
        *savedPath = path;
    return true;
}

void Application::copyResult(EditorItem *editor)
{
    const QImage img = editor->renderResult();
    if (img.isNull())
        return;
    QGuiApplication::clipboard()->setImage(img);
    hideOverlays();
}

void Application::saveResult(EditorItem *editor, QQuickView *view)
{
    const QImage img = editor->renderResult();
    if (img.isNull())
        return;

    Settings *settings = Settings::instance();
    QSettings s;
    QString dir = s.value(QStringLiteral("save/lastDir"), settings->saveFolder()).toString();
    if (!QDir(dir).exists())
        dir = settings->saveFolder();

    const QString pngFilter = tr("PNG image (*.png)");
    const QString jpgFilter = tr("JPEG image (*.jpg *.jpeg)");
    const bool jpgFirst = settings->imageFormat() == QLatin1String("jpg");

    QFileDialog dialog;
    dialog.setWindowTitle(tr("Save screenshot"));
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setFileMode(QFileDialog::AnyFile);
    dialog.setNameFilters(jpgFirst ? QStringList{jpgFilter, pngFilter} : QStringList{pngFilter, jpgFilter});
    dialog.setDefaultSuffix(settings->fileExtension());
    dialog.setDirectory(dir);
    dialog.selectFile(fp::fileNameFromPattern(settings->fileNamePattern()) + QLatin1Char('.') + settings->fileExtension());
    dialog.winId(); // create the native window so we can parent it
    if (dialog.windowHandle())
        dialog.windowHandle()->setTransientParent(view);

    if (dialog.exec() != QDialog::Accepted || dialog.selectedFiles().isEmpty()) {
        view->requestActivate();
        return;
    }

    QString path = dialog.selectedFiles().constFirst();
    if (QFileInfo(path).suffix().isEmpty())
        path += dialog.selectedNameFilter() == jpgFilter ? QStringLiteral(".jpg") : QStringLiteral(".png");

    if (!writeImage(img, path)) {
        QMessageBox::warning(nullptr, tr("Flash Print"), tr("Could not save the image to\n%1").arg(path));
        view->requestActivate();
        return;
    }
    s.setValue(QStringLiteral("save/lastDir"), QFileInfo(path).absolutePath());
    hideOverlays();
}

void Application::notify(const QString &message)
{
    if (m_tray && QSystemTrayIcon::supportsMessages())
        m_tray->showMessage(QStringLiteral("Flash Print"), message, fp::appIcon(), 4000);
    else
        qWarning("Flash Print: %s", qPrintable(message));
}
