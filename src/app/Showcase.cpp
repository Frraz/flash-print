#include "app/Showcase.h"

#include <QFont>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtMath>

namespace showcase {

namespace {

struct Palette
{
    QColor page, sidebar, card, border, text, dim, faint, accent, accentSoft, good, goodBg, chrome, chromeTab, field;
};

Palette palette(bool light)
{
    if (light)
        return {QColor("#F6F7FB"), QColor("#FFFFFF"), QColor("#FFFFFF"), QColor("#E6E8EF"), QColor("#111827"),
                QColor("#6B7280"), QColor("#E9EBF1"), QColor("#6366F1"), QColor(99, 102, 241, 46),
                QColor("#15803D"), QColor("#DCFCE7"), QColor("#E9EBF1"), QColor("#F6F7FB"), QColor("#FFFFFF")};
    return {QColor("#0F1116"), QColor("#13161C"), QColor("#191C23"), QColor("#262A33"), QColor("#E8EAF0"),
            QColor("#8B90A0"), QColor("#232731"), QColor("#818CF8"), QColor(129, 140, 248, 52),
            QColor("#4ADE80"), QColor(34, 197, 94, 40), QColor("#1B1E25"), QColor("#0F1116"), QColor("#242832")};
}

QFont font(qreal px, int weight = QFont::Normal)
{
    QFont f;
    f.setFamilies({QStringLiteral("Inter"), QStringLiteral("Ubuntu Sans"), QStringLiteral("Noto Sans"),
                   QStringLiteral("Cantarell"), QStringLiteral("Segoe UI"), QStringLiteral("Helvetica Neue")});
    f.setPixelSize(qMax(1, qRound(px)));
    f.setWeight(QFont::Weight(weight));
    return f;
}

void text(QPainter &p, const QPointF &baseline, const QString &s, qreal px, const QColor &c, int weight = QFont::Normal)
{
    p.setFont(font(px, weight));
    p.setPen(c);
    p.drawText(baseline, s);
}

qreal textWidth(const QString &s, qreal px, int weight = QFont::Normal)
{
    return QFontMetricsF(font(px, weight)).horizontalAdvance(s);
}

void wallpaper(QPainter &p, const QRectF &r, bool light)
{
    QLinearGradient bg(r.topLeft(), r.bottomRight());
    if (light) {
        bg.setColorAt(0, QColor("#DBE4FF"));
        bg.setColorAt(0.55, QColor("#EDE7FF"));
        bg.setColorAt(1, QColor("#FFE4F1"));
    } else {
        bg.setColorAt(0, QColor("#0B1024"));
        bg.setColorAt(0.5, QColor("#231A4F"));
        bg.setColorAt(1, QColor("#0B3A4A"));
    }
    p.fillRect(r, bg);
    auto blob = [&](QPointF c, qreal radius, QColor col) {
        QRadialGradient g(c, radius);
        g.setColorAt(0, col);
        col.setAlpha(0);
        g.setColorAt(1, col);
        p.fillRect(r, g);
    };
    const qreal w = r.width(), h = r.height();
    blob({w * 0.82, h * 0.18}, w * 0.38, light ? QColor(255, 182, 213, 150) : QColor(219, 39, 119, 70));
    blob({w * 0.12, h * 0.9}, w * 0.4, light ? QColor(167, 196, 255, 160) : QColor(14, 165, 233, 60));
}

void topBar(QPainter &p, qreal width, bool light)
{
    p.fillRect(QRectF(0, 0, width, 30), light ? QColor(255, 255, 255, 110) : QColor(0, 0, 0, 120));
    const QColor c = light ? QColor("#1F2937") : QColor("#E5E7EB");
    const QString clock = QStringLiteral("Thu 28  10:42");
    text(p, {width / 2 - textWidth(clock, 13, QFont::DemiBold) / 2, 20}, clock, 13, c, QFont::DemiBold);
    text(p, {16, 20}, QStringLiteral("Activities"), 13, c, QFont::DemiBold);
    p.setPen(Qt::NoPen);
    p.setBrush(c);
    for (int i = 0; i < 3; ++i)
        p.drawEllipse(QPointF(width - 70 + i * 22, 15), 4.5, 4.5);
}

// Browser window chrome; returns the page area.
QRectF browser(QPainter &p, const QRectF &win, const Palette &pal, bool light, const QString &tab, const QString &url)
{
    // Shadow
    for (int i = 0; i < 14; ++i) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, light ? 5 : 9));
        p.drawRoundedRect(win.adjusted(-i, -i + 10, i, i + 14), 14 + i, 14 + i);
    }
    QPainterPath shape;
    shape.addRoundedRect(win, 14, 14);
    p.save();
    p.setClipPath(shape);
    p.fillRect(win, pal.page);
    const QRectF tabs(win.left(), win.top(), win.width(), 46);
    p.fillRect(tabs, pal.chrome);
    // Window buttons
    const QColor dots[3] = {QColor("#FF5F57"), QColor("#FEBC2E"), QColor("#28C840")};
    for (int i = 0; i < 3; ++i) {
        p.setBrush(dots[i]);
        p.drawEllipse(QPointF(win.left() + 22 + i * 20, win.top() + 23), 6.5, 6.5);
    }
    // Active tab
    const QRectF active(win.left() + 92, win.top() + 8, 250, 38);
    p.setBrush(pal.chromeTab);
    p.drawRoundedRect(active.adjusted(0, 0, 0, 12), 10, 10);
    p.setBrush(pal.accent);
    p.drawRoundedRect(QRectF(active.left() + 14, active.top() + 12, 14, 14), 4, 4);
    text(p, {active.left() + 38, active.top() + 24}, tab, 13, pal.text, QFont::Medium);
    text(p, {active.right() + 26, active.top() + 24}, QStringLiteral("Docs"), 13, pal.dim);
    // Address bar
    const QRectF bar(win.left(), tabs.bottom(), win.width(), 44);
    p.fillRect(bar, pal.chromeTab);
    p.setBrush(pal.dim);
    for (int i = 0; i < 3; ++i)
        p.drawEllipse(QPointF(bar.left() + 26 + i * 26, bar.center().y()), 3.2, 3.2);
    const QRectF field(bar.left() + 110, bar.top() + 7, bar.width() - 220, 30);
    p.setBrush(pal.field);
    p.setPen(QPen(pal.border, 1));
    p.drawRoundedRect(field, 15, 15);
    p.setPen(Qt::NoPen);
    text(p, {field.left() + 18, field.center().y() + 5}, url, 13, pal.dim);
    p.fillRect(QRectF(win.left(), bar.bottom(), win.width(), 1), pal.border);
    p.restore();
    p.setPen(QPen(light ? QColor(0, 0, 0, 30) : QColor(255, 255, 255, 26), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(win.adjusted(0.5, 0.5, -0.5, -0.5), 14, 14);
    return QRectF(win.left(), bar.bottom() + 1, win.width(), win.bottom() - bar.bottom() - 1);
}

void card(QPainter &p, const QRectF &r, const Palette &pal)
{
    p.setPen(QPen(pal.border, 1));
    p.setBrush(pal.card);
    p.drawRoundedRect(r, 14, 14);
    p.setPen(Qt::NoPen);
}

QPainterPath smoothThrough(const QVector<QPointF> &pts)
{
    QPainterPath path(pts.first());
    for (int i = 1; i < pts.size(); ++i) {
        const QPointF a = pts[i - 1], b = pts[i];
        const qreal dx = (b.x() - a.x()) * 0.45;
        path.cubicTo(a + QPointF(dx, 0), b - QPointF(dx, 0), b);
    }
    return path;
}

fp::Annotation make(fp::Tool type, QColor color, qreal width, QPointF p1, QPointF p2 = {})
{
    fp::Annotation a;
    a.type = type;
    a.color = color;
    a.width = width;
    a.p1 = p1;
    a.p2 = p2.isNull() ? p1 : p2;
    return a;
}

} // namespace

Scene dashboard(const QSize &logical, qreal dpr, bool light, const QString &lang)
{
    const bool pt = lang.startsWith(QLatin1String("pt"));
    const Palette pal = palette(light);
    Scene scene;
    scene.image = QImage((QSizeF(logical) * dpr).toSize(), QImage::Format_RGB32);
    QPainter p(&scene.image);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    p.scale(dpr, dpr);
    const qreal W = logical.width(), H = logical.height();
    wallpaper(p, QRectF(0, 0, W, H), light);
    topBar(p, W, light);

    const QRectF win(90, 52, W - 180, H - 84);
    const QRectF content = browser(p, win, pal, light, QStringLiteral("Acme · Analytics"),
                                   QStringLiteral("acme.app/dashboard"));

    // Sidebar
    const QRectF side(content.left(), content.top(), 228, content.height());
    p.save();
    QPainterPath clip;
    clip.addRoundedRect(win, 14, 14);
    p.setClipPath(clip);
    p.fillRect(side, pal.sidebar);
    p.fillRect(QRectF(side.right(), side.top(), 1, side.height()), pal.border);
    p.restore();
    {
        QLinearGradient g(side.left() + 24, side.top() + 26, side.left() + 56, side.top() + 58);
        g.setColorAt(0, QColor("#6366F1"));
        g.setColorAt(1, QColor("#EC4899"));
        p.setBrush(g);
        p.drawRoundedRect(QRectF(side.left() + 24, side.top() + 26, 32, 32), 9, 9);
        text(p, {side.left() + 68, side.top() + 48}, QStringLiteral("Acme"), 18, pal.text, QFont::Bold);
        const QStringList items = pt ? QStringList{QStringLiteral("Painel"), QStringLiteral("Clientes"),
                                                   QStringLiteral("Relatórios"), QStringLiteral("Cobrança"),
                                                   QStringLiteral("Configurações")}
                                     : QStringList{QStringLiteral("Dashboard"), QStringLiteral("Customers"),
                                                   QStringLiteral("Reports"), QStringLiteral("Billing"),
                                                   QStringLiteral("Settings")};
        for (int i = 0; i < items.size(); ++i) {
            const QRectF item(side.left() + 14, side.top() + 92 + i * 44, side.width() - 28, 36);
            if (i == 0) {
                p.setBrush(pal.accentSoft);
                p.drawRoundedRect(item, 9, 9);
            }
            p.setBrush(i == 0 ? pal.accent : pal.dim);
            p.drawRoundedRect(QRectF(item.left() + 12, item.center().y() - 7, 14, 14), 4, 4);
            text(p, {item.left() + 38, item.center().y() + 5}, items[i], 14, i == 0 ? pal.text : pal.dim,
                 i == 0 ? QFont::DemiBold : QFont::Normal);
        }
    }

    // Header
    const qreal x0 = side.right() + 36, x1 = content.right() - 36, mainW = x1 - x0;
    text(p, {x0, content.top() + 50}, pt ? QStringLiteral("Painel") : QStringLiteral("Dashboard"), 28, pal.text,
         QFont::Bold);
    text(p, {x0, content.top() + 76},
         pt ? QStringLiteral("Últimos 30 dias · atualizado há 2 min") : QStringLiteral("Last 30 days · updated 2 min ago"),
         14, pal.dim);
    {
        const QString b = pt ? QStringLiteral("Exportar") : QStringLiteral("Export");
        const QRectF btn(x1 - textWidth(b, 14, QFont::DemiBold) - 36, content.top() + 34, textWidth(b, 14, QFont::DemiBold) + 36, 38);
        p.setBrush(pal.accent);
        p.drawRoundedRect(btn, 10, 10);
        text(p, {btn.left() + 18, btn.center().y() + 5}, b, 14, QColor("#FFFFFF"), QFont::DemiBold);
    }

    // Stat cards
    const qreal gap = 22, cardsTop = content.top() + 104, cardH = 116;
    const qreal cardW = (mainW - 2 * gap) / 3;
    struct Stat { QString title, value, delta; };
    const Stat stats[3] = {
        {pt ? QStringLiteral("Receita") : QStringLiteral("Revenue"), QStringLiteral("$48,290"), QStringLiteral("+38%")},
        {pt ? QStringLiteral("Novos clientes") : QStringLiteral("New customers"), QStringLiteral("1,284"), QStringLiteral("+12%")},
        {pt ? QStringLiteral("Conversão") : QStringLiteral("Conversion"), QStringLiteral("4.6%"), QStringLiteral("+0.8")},
    };
    QRectF badge0, card0;
    for (int i = 0; i < 3; ++i) {
        const QRectF r(x0 + i * (cardW + gap), cardsTop, cardW, cardH);
        card(p, r, pal);
        text(p, {r.left() + 22, r.top() + 34}, stats[i].title, 14, pal.dim, QFont::Medium);
        text(p, {r.left() + 22, r.top() + 82}, stats[i].value, 32, pal.text, QFont::Bold);
        const qreal bw = textWidth(stats[i].delta, 13, QFont::DemiBold) + 20;
        const QRectF badge(r.right() - 22 - bw, r.top() + 58, bw, 26);
        p.setBrush(pal.goodBg);
        p.drawRoundedRect(badge, 13, 13);
        text(p, {badge.left() + 10, badge.center().y() + 4.5}, stats[i].delta, 13, pal.good, QFont::DemiBold);
        if (i == 0) {
            badge0 = badge;
            card0 = r;
        }
    }

    // Chart
    const qreal rowTop = cardsTop + cardH + gap, rowH = 268;
    const QRectF chart(x0, rowTop, mainW * 0.6, rowH);
    card(p, chart, pal);
    text(p, {chart.left() + 22, chart.top() + 34}, pt ? QStringLiteral("Receita por mês") : QStringLiteral("Revenue by month"),
         15, pal.text, QFont::DemiBold);
    const QRectF plot(chart.left() + 26, chart.top() + 60, chart.width() - 52, chart.height() - 96);
    p.setPen(QPen(pal.faint, 1, Qt::DashLine));
    for (int i = 0; i <= 3; ++i)
        p.drawLine(QPointF(plot.left(), plot.top() + i * plot.height() / 3), QPointF(plot.right(), plot.top() + i * plot.height() / 3));
    p.setPen(Qt::NoPen);
    const qreal values[12] = {0.32, 0.38, 0.35, 0.47, 0.44, 0.52, 0.58, 0.55, 0.66, 0.93, 0.74, 0.79};
    QVector<QPointF> pts;
    for (int i = 0; i < 12; ++i)
        pts << QPointF(plot.left() + i * plot.width() / 11, plot.bottom() - values[i] * plot.height());
    const QPainterPath line = smoothThrough(pts);
    QPainterPath area = line;
    area.lineTo(plot.bottomRight());
    area.lineTo(plot.bottomLeft());
    area.closeSubpath();
    QLinearGradient fill(0, plot.top(), 0, plot.bottom());
    QColor a1 = pal.accent;
    a1.setAlpha(110);
    QColor a2 = pal.accent;
    a2.setAlpha(0);
    fill.setColorAt(0, a1);
    fill.setColorAt(1, a2);
    p.fillPath(area, fill);
    p.strokePath(line, QPen(pal.accent, 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    const QPointF peak = pts[9];
    p.setBrush(pal.card);
    p.setPen(QPen(pal.accent, 3));
    p.drawEllipse(peak, 6.5, 6.5);
    p.setPen(Qt::NoPen);
    const QStringList months = pt ? QStringList{QStringLiteral("Jan"), QStringLiteral("Mar"), QStringLiteral("Mai"),
                                                QStringLiteral("Jul"), QStringLiteral("Set"), QStringLiteral("Nov")}
                                  : QStringList{QStringLiteral("Jan"), QStringLiteral("Mar"), QStringLiteral("May"),
                                                QStringLiteral("Jul"), QStringLiteral("Sep"), QStringLiteral("Nov")};
    for (int i = 0; i < months.size(); ++i)
        text(p, {plot.left() + i * 2 * plot.width() / 11 - 10, chart.bottom() - 14}, months[i], 12, pal.dim);

    // Customers table
    const QRectF table(chart.right() + gap, rowTop, x1 - chart.right() - gap, rowH);
    card(p, table, pal);
    text(p, {table.left() + 22, table.top() + 34}, pt ? QStringLiteral("Clientes recentes") : QStringLiteral("Recent customers"),
         15, pal.text, QFont::DemiBold);
    const char *names[5] = {"Ana Souza", "Bruno Lima", "Carla Dias", "Diego Rocha", "Elisa Prado"};
    const char *mails[5] = {"ana@souza.dev", "bruno@lima.io", "carla.d@mail.com", "diego@rocha.co", "elisa@prado.app"};
    const char *amounts[5] = {"$1,240", "$980", "$2,310", "$640", "$1,870"};
    const QColor avatars[5] = {QColor("#F472B6"), QColor("#60A5FA"), QColor("#34D399"), QColor("#FBBF24"), QColor("#A78BFA")};
    QVector<QRectF> emails;
    for (int i = 0; i < 5; ++i) {
        const qreal y = table.top() + 58 + i * 40;
        p.setBrush(avatars[i]);
        p.drawEllipse(QPointF(table.left() + 38, y + 16), 14, 14);
        text(p, {table.left() + 32, y + 21}, QString(QChar(names[i][0])), 13, QColor("#FFFFFF"), QFont::Bold);
        text(p, {table.left() + 62, y + 13}, QString::fromLatin1(names[i]), 13.5, pal.text, QFont::DemiBold);
        const QString mail = QString::fromLatin1(mails[i]);
        text(p, {table.left() + 62, y + 30}, mail, 12, pal.dim);
        emails << QRectF(table.left() + 59, y + 19, textWidth(mail, 12) + 6, 15);
        const QString amount = QString::fromLatin1(amounts[i]);
        text(p, {table.right() - 22 - textWidth(amount, 13.5, QFont::DemiBold), y + 21}, amount, 13.5, pal.text,
             QFont::DemiBold);
        if (i < 4)
            p.fillRect(QRectF(table.left() + 22, y + 37, table.width() - 44, 1), pal.border);
    }
    p.end();

    // Selection and annotations (logical coordinates)
    scene.selection = QRectF(x0 - 18, cardsTop - 18, mainW + 36, rowTop + rowH - cardsTop + 36);
    const QColor red(255, 69, 58), blue(10, 132, 255), green(48, 209, 88);

    fp::Annotation box = make(fp::Tool::Rect, blue, 4, badge0.topLeft() - QPointF(9, 8), badge0.bottomRight() + QPointF(9, 8));
    box.cornerRadius = 12;
    scene.annotations << box;

    fp::Annotation label = make(fp::Tool::Text, red, 4, QPointF(peak.x() - 330, plot.top() - 30));
    label.text = pt ? QStringLiteral("Melhor mês do ano!") : QStringLiteral("Best month ever!");
    label.fontSize = 30;
    scene.annotations << label;

    fp::Annotation arrow = make(fp::Tool::Arrow, red, 6, QPointF(peak.x() - 150, plot.top() + 22), peak + QPointF(-12, 6));
    scene.annotations << arrow;

    for (const QRectF &mail : emails) { // privacy: only the e-mails
        fp::Annotation blur = make(fp::Tool::Blur, red, 4, mail.topLeft(), mail.bottomRight());
        blur.intensity = 5;
        scene.annotations << blur;
    }

    // Numbered steps sit on the cards' top-left corners.
    const QPointF steps[3] = {card0.topLeft() + QPointF(2, 2), chart.topLeft() + QPointF(2, 2), table.topLeft() + QPointF(2, 2)};
    for (int i = 0; i < 3; ++i) {
        fp::Annotation c = make(fp::Tool::Counter, green, 3, steps[i]);
        c.number = i + 1;
        scene.annotations << c;
    }
    scene.selected = 0;
    return scene;
}

QImage article(int width, qreal dpr, bool light)
{
    const Palette pal = palette(light);
    const qreal W = width / dpr, H = 3600;
    QImage img(width, qRound(H * dpr), QImage::Format_RGB32);
    img.fill(pal.page);
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    p.scale(dpr, dpr);
    const qreal colW = qMin(720.0, W - 120), x = (W - colW) / 2;
    qreal y = 56;

    auto paragraph = [&](const QString &s) {
        p.setFont(font(17));
        p.setPen(light ? QColor("#374151") : QColor("#C9CDD8"));
        const QRectF r(x, y, colW, 2000);
        const QRectF used = p.boundingRect(r, Qt::TextWordWrap, s);
        p.drawText(r, Qt::TextWordWrap, s);
        y += used.height() + 22;
    };
    auto heading = [&](const QString &s) {
        y += 12;
        text(p, {x, y + 26}, s, 26, pal.text, QFont::Bold);
        y += 52;
    };
    auto picture = [&](QColor a, QColor b, qreal h) {
        const QRectF r(x, y, colW, h);
        QLinearGradient g(r.topLeft(), r.bottomRight());
        g.setColorAt(0, a);
        g.setColorAt(1, b);
        QPainterPath clip;
        clip.addRoundedRect(r, 16, 16);
        p.save();
        p.setClipPath(clip);
        p.fillRect(r, g);
        // Hills
        QPainterPath hills(QPointF(r.left(), r.bottom()));
        hills.cubicTo(r.left() + colW * 0.25, r.top() + h * 0.35, r.left() + colW * 0.45, r.top() + h * 0.75, r.left() + colW * 0.62, r.top() + h * 0.5);
        hills.cubicTo(r.left() + colW * 0.78, r.top() + h * 0.3, r.left() + colW * 0.9, r.top() + h * 0.6, r.right(), r.top() + h * 0.45);
        hills.lineTo(r.bottomRight());
        hills.closeSubpath();
        p.fillPath(hills, QColor(255, 255, 255, 60));
        p.setBrush(QColor(255, 255, 255, 190));
        p.drawEllipse(QPointF(r.left() + colW * 0.78, r.top() + h * 0.28), h * 0.09, h * 0.09);
        p.restore();
        y += h + 30;
    };

    text(p, {x, y + 14}, QStringLiteral("ENGINEERING · 8 MIN READ"), 13, pal.accent, QFont::Bold);
    y += 34;
    p.setFont(font(44, QFont::Bold));
    p.setPen(pal.text);
    {
        const QRectF r(x, y, colW, 400);
        const QString title = QStringLiteral("How we made our app twice as fast");
        const QRectF used = p.boundingRect(r, Qt::TextWordWrap, title);
        p.drawText(r, Qt::TextWordWrap, title);
        y += used.height() + 18;
    }
    p.setBrush(QColor("#A78BFA"));
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(x + 18, y + 18), 18, 18);
    text(p, {x + 48, y + 14}, QStringLiteral("Marina Alves"), 15, pal.text, QFont::DemiBold);
    text(p, {x + 48, y + 33}, QStringLiteral("November 28 · Performance"), 13, pal.dim);
    y += 64;
    picture(QColor("#6366F1"), QColor("#EC4899"), 300);

    const QString lorem[] = {
        QStringLiteral("Speed is a feature. When an action responds in under a hundred milliseconds, people stop noticing the tool and start noticing their work. This is the story of how we found where the time went, and the handful of changes that gave it back."),
        QStringLiteral("The first surprise was that the expensive part wasn't the work itself. It was doing the same work again and again: every mouse move repainted the whole screen, even when only a few pixels had changed."),
        QStringLiteral("Measuring before changing anything kept us honest. A simple counter of repainted pixels per frame told us more than hours of guessing, and it became the test that guards the fix today."),
        QStringLiteral("Caching the results of slow effects was the second win. Blurring a region once and reusing it while nothing changes sounds obvious, but it was easy to miss inside a paint routine that runs sixty times a second."),
        QStringLiteral("Finally, we looked at the algorithms. A coarse pass that finds a few good candidates, followed by an exact check on those only, turned a forty-millisecond step into thirteen without giving up any accuracy."),
    };
    paragraph(lorem[0]);
    paragraph(lorem[1]);
    heading(QStringLiteral("Measure first"));
    paragraph(lorem[2]);
    {
        const QRectF r(x, y, colW, 132);
        p.setBrush(light ? QColor("#111827") : QColor("#0B0D12"));
        p.drawRoundedRect(r, 14, 14);
        const QStringList code = {QStringLiteral("const QRectF dirty = before | after;"),
                                  QStringLiteral("update(dirty.toAlignedRect());   // not update()"),
                                  QStringLiteral("// 1.5% of the screen instead of 100%")};
        QFont mono = font(15);
        mono.setFamilies({QStringLiteral("JetBrains Mono"), QStringLiteral("Ubuntu Mono"), QStringLiteral("DejaVu Sans Mono"),
                          QStringLiteral("monospace")});
        p.setFont(mono);
        for (int i = 0; i < code.size(); ++i) {
            p.setPen(i == 2 ? QColor("#6B7280") : QColor("#E5E7EB"));
            p.drawText(QPointF(x + 24, y + 42 + i * 30), code[i]);
        }
        p.setPen(Qt::NoPen);
        y += 132 + 30;
    }
    paragraph(lorem[3]);
    picture(QColor("#0EA5E9"), QColor("#22C55E"), 260);
    heading(QStringLiteral("Smarter, not harder"));
    paragraph(lorem[4]);
    {
        const QRectF r(x, y, colW, 96);
        p.setBrush(pal.accentSoft);
        p.drawRoundedRect(r, 14, 14);
        p.setBrush(pal.accent);
        p.drawRoundedRect(QRectF(x, y, 5, 96), 2.5, 2.5);
        p.setFont(font(19, QFont::DemiBold));
        p.setPen(pal.text);
        p.drawText(QRectF(x + 28, y, colW - 48, 96), Qt::AlignVCenter | Qt::TextWordWrap,
                   QStringLiteral("“The fastest code is the code that doesn't run.”"));
        y += 96 + 30;
    }
    paragraph(lorem[0]);
    picture(QColor("#F59E0B"), QColor("#EF4444"), 240);
    paragraph(lorem[2]);
    paragraph(lorem[1]);
    return img;
}

QImage browserDesktop(const QSize &logical, qreal dpr, bool light, const QImage &page, int offset, QRectF *content)
{
    const Palette pal = palette(light);
    QImage img((QSizeF(logical) * dpr).toSize(), QImage::Format_RGB32);
    QPainter p(&img);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    p.scale(dpr, dpr);
    const qreal W = logical.width(), H = logical.height();
    wallpaper(p, QRectF(0, 0, W, H), light);
    topBar(p, W, light);
    const QRectF win(60, 52, W * 0.66, H - 84);
    const QRectF area = browser(p, win, pal, light, QStringLiteral("Engineering blog"),
                                QStringLiteral("blog.acme.app/twice-as-fast"));
    QPainterPath clip;
    clip.addRoundedRect(win, 14, 14);
    p.setClipPath(clip);
    const QRect src(0, offset, qRound(area.width() * dpr), qRound(area.height() * dpr));
    p.drawImage(area, page, src);
    p.end();
    if (content)
        *content = area;
    return img;
}

QImage frame(const QImage &shot, bool light, int width)
{
    const int m = qRound(shot.width() * 0.06);
    const QSize canvasSize(shot.width() + 2 * m, shot.height() + 2 * m);
    QImage canvas(canvasSize, QImage::Format_ARGB32_Premultiplied);
    QPainter p(&canvas);
    p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    QLinearGradient bg(0, 0, canvasSize.width(), canvasSize.height());
    if (light) {
        bg.setColorAt(0, QColor("#C7D2FE"));
        bg.setColorAt(0.5, QColor("#E9D5FF"));
        bg.setColorAt(1, QColor("#FBCFE8"));
    } else {
        bg.setColorAt(0, QColor("#4338CA"));
        bg.setColorAt(0.55, QColor("#7C3AED"));
        bg.setColorAt(1, QColor("#DB2777"));
    }
    p.fillRect(canvas.rect(), bg);

    const QRectF target(m, m, shot.width(), shot.height());
    const qreal radius = shot.width() / 110.0;
    // Soft shadow: a blurred dark rounded rect (cheap blur by down/up-scaling).
    {
        const int k = 10;
        QImage shadow(canvasSize / k, QImage::Format_ARGB32_Premultiplied);
        shadow.fill(Qt::transparent);
        QPainter sp(&shadow);
        sp.setRenderHint(QPainter::Antialiasing);
        sp.setPen(Qt::NoPen);
        sp.setBrush(QColor(0, 0, 0, light ? 70 : 120));
        const QRectF s(target.left() / k, (target.top() + m * 0.22) / k, target.width() / k, target.height() / k);
        sp.drawRoundedRect(s, radius / k, radius / k);
        sp.end();
        shadow = shadow.scaled(shadow.size() / 3, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                     .scaled(canvasSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        p.drawImage(0, 0, shadow);
    }
    QPainterPath clip;
    clip.addRoundedRect(target, radius, radius);
    p.save();
    p.setClipPath(clip);
    p.drawImage(target, shot);
    p.restore();
    p.setPen(QPen(QColor(255, 255, 255, light ? 160 : 60), qMax(1.0, shot.width() / 1600.0)));
    p.setBrush(Qt::NoBrush);
    p.drawPath(clip);
    p.end();
    return canvas.scaledToWidth(width, Qt::SmoothTransformation);
}

} // namespace showcase
