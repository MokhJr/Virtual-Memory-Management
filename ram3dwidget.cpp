#include "ram3dwidget.h"

#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QVector3D>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace {

const double kPi = 3.14159265358979323846;

double clamp01(double x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
double ease(double x) { x = clamp01(x); return x * x * (3 - 2 * x); }

QColor mix(const QColor &a, const QColor &b, double t)
{
    t = clamp01(t);
    return QColor(int(a.red() + (b.red() - a.red()) * t),
                  int(a.green() + (b.green() - a.green()) * t),
                  int(a.blue() + (b.blue() - a.blue()) * t));
}

const QColor PCB(14, 84, 52);
const QColor GOLD(222, 176, 64);
const QColor MINT(61, 220, 151);
const QColor REDC(235, 72, 60);
const QColor CHIPC(22, 24, 28);

struct Face {
    QPolygonF poly;
    double depth = 0;
    int layer = 0;
    QColor col, edge;
    QString label;
    QPointF lpos;
    double lpx = 10;
    QColor lcol;
};

struct Glow {
    QPointF pos;
    double r;
    QColor col;
};

struct Renderer {
    double cyaw, syaw, cpit, spit, f, cx, cy, camDist;
    QVector<Face> faces;
    QVector<Glow> glows;

    QVector3D rot(const QVector3D &v) const
    {
        double x = v.x() * cyaw + v.z() * syaw;
        double z = -v.x() * syaw + v.z() * cyaw;
        double y = v.y();
        double y2 = y * cpit - z * spit;
        double z2 = y * spit + z * cpit;
        return QVector3D(float(x), float(y2), float(z2));
    }

    bool project(const QVector3D &w, QPointF &out, double &zc) const
    {
        QVector3D r = rot(w);
        zc = camDist - r.z();
        if (zc < 1.0) return false;
        out = QPointF(cx + f * r.x() / zc, cy - f * r.y() / zc);
        return true;
    }

    void addBox(const QVector3D &c, const QVector3D &s, const QColor &col, int layer,
                bool emissive = false, const QString &label = QString(),
                double labelUnits = 0.7, const QColor &lcol = GOLD)
    {
        static const int idx[6][4] = { {4, 5, 7, 6}, {0, 2, 3, 1}, {1, 3, 7, 5},
                                       {0, 4, 6, 2}, {2, 6, 7, 3}, {0, 1, 5, 4} };
        const QVector3D nrm[6] = { QVector3D(0, 0, 1), QVector3D(0, 0, -1), QVector3D(1, 0, 0),
                                   QVector3D(-1, 0, 0), QVector3D(0, 1, 0), QVector3D(0, -1, 0) };
        static const QVector3D L = QVector3D(-0.4f, 0.7f, -0.8f).normalized();

        QVector3D cc[8];
        for (int i = 0; i < 8; ++i) {
            QVector3D w(c.x() + ((i & 1) ? s.x() : -s.x()) * 0.5f,
                        c.y() + ((i & 2) ? s.y() : -s.y()) * 0.5f,
                        c.z() + ((i & 4) ? s.z() : -s.z()) * 0.5f);
            QVector3D r = rot(w);
            cc[i] = QVector3D(r.x(), r.y(), float(camDist) - r.z());
            if (cc[i].z() < 1.0f) return;
        }

        for (int k = 0; k < 6; ++k) {
            QVector3D nr = rot(nrm[k]);
            QVector3D nc(nr.x(), nr.y(), -nr.z());
            QVector3D center = (cc[idx[k][0]] + cc[idx[k][1]] + cc[idx[k][2]] + cc[idx[k][3]]) / 4.0f;
            if (QVector3D::dotProduct(nc, center) >= 0) continue;   // back face

            Face fc;
            for (int j = 0; j < 4; ++j) {
                const QVector3D &p = cc[idx[k][j]];
                fc.poly << QPointF(cx + f * p.x() / p.z(), cy - f * p.y() / p.z());
            }
            fc.depth = center.z();
            fc.layer = layer;
            double b = emissive ? 1.0 : 0.42 + 0.58 * std::max(0.0f, QVector3D::dotProduct(nc, L));
            fc.col = QColor(std::min(255, int(col.red() * b)), std::min(255, int(col.green() * b)),
                            std::min(255, int(col.blue() * b)));
            fc.edge = QColor(0, 0, 0, 100);
            if (k == 0 && !label.isEmpty()) {
                fc.label = label;
                fc.lpos = QPointF(cx + f * center.x() / center.z(), cy - f * center.y() / center.z());
                fc.lpx = labelUnits * f / center.z();
                fc.lcol = lcol;
            }
            faces.push_back(fc);
        }
    }

    void addText(const QVector3D &pos, const QString &txt, double units, const QColor &col, int layer)
    {
        QPointF sp;
        double zc;
        if (!project(pos, sp, zc)) return;
        Face fc;
        fc.depth = zc;
        fc.layer = layer;
        fc.label = txt;
        fc.lpos = sp;
        fc.lpx = units * f / zc;
        fc.lcol = col;
        faces.push_back(fc);
    }
};

} // namespace

Ram3DWidget::Ram3DWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(330);
    setMouseTracking(false);
    setFrameCount(4);
    m_status = QStringLiteral("Ready. Press Play or Next to start the simulation.");

    for (int i = 0; i < 46; ++i) {
        Particle p;
        p.x = QRandomGenerator::global()->generateDouble();
        p.y = QRandomGenerator::global()->generateDouble();
        p.speed = 0.02 + QRandomGenerator::global()->generateDouble() * 0.05;
        p.phase = QRandomGenerator::global()->generateDouble() * 6.28;
        p.size = 1.0 + QRandomGenerator::global()->generateDouble() * 2.2;
        m_particles.push_back(p);
    }

    m_clock.start();
    connect(&m_timer, &QTimer::timeout, this, &Ram3DWidget::tick);
    m_timer.start(16);
}

void Ram3DWidget::setFrameCount(int n)
{
    m_frames = std::max(1, std::min(8, n));
    clearState();
}

void Ram3DWidget::clearState()
{
    m_prev = QVector<int>(m_frames, -1);
    m_cur = QVector<int>(m_frames, -1);
    m_refBits = QVector<int>(m_frames, 0);
    m_hand = -1;
    m_touched = -1;
    m_victimPage = -1;
    m_page = -1;
    m_fault = false;
    m_t = 1.0;
    m_status = QStringLiteral("RAM is empty. Press Play or Next.");
    update();
}

void Ram3DWidget::applyStep(const QVector<int> &prevFrames, const Step &step, bool animate)
{
    m_prev = prevFrames;
    if (m_prev.size() != m_frames) m_prev = QVector<int>(m_frames, -1);
    m_cur = step.frames;
    if (m_cur.size() != m_frames) m_cur = QVector<int>(m_frames, -1);
    m_touched = step.frameTouched;
    m_page = step.page;
    m_fault = step.fault;
    m_victimPage = step.victimPage;
    m_refBits = step.refBits;
    m_hand = step.hand;
    m_status = QStringLiteral("[%1] %2").arg(step.index + 1).arg(step.note);
    m_t = animate ? 0.0 : 1.0;
    update();
}

void Ram3DWidget::tick()
{
    double dt = m_clock.restart() / 1000.0;
    if (dt > 0.1) dt = 0.1;
    m_time += dt;
    if (m_t < 1.0) {
        m_t += dt * 1000.0 * m_speed / m_duration;
        if (m_t >= 1.0) {
            m_t = 1.0;
            emit animationFinished();
        }
    }
    update();
}

void Ram3DWidget::mousePressEvent(QMouseEvent *e)
{
    m_dragging = true;
    m_lastPos = e->pos();
}

void Ram3DWidget::mouseMoveEvent(QMouseEvent *e)
{
    if (!m_dragging) return;
    QPoint d = e->pos() - m_lastPos;
    m_lastPos = e->pos();
    m_userYaw = std::max(-1.1, std::min(1.1, m_userYaw + d.x() * 0.008));
    m_userPitch = std::max(-0.8, std::min(0.15, m_userPitch + d.y() * 0.006));
}

void Ram3DWidget::mouseReleaseEvent(QMouseEvent *) { m_dragging = false; }

void Ram3DWidget::mouseDoubleClickEvent(QMouseEvent *)
{
    m_userYaw = 0.0;
    m_userPitch = -0.28;
    m_zoom = 1.0;
}

void Ram3DWidget::wheelEvent(QWheelEvent *e)
{
    double steps = e->angleDelta().y() / 120.0;
    m_zoom = std::max(0.6, std::min(1.8, m_zoom * std::pow(1.1, steps)));
}

void Ram3DWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    const int w = width(), h = height();

    // ---------- background ----------
    QRadialGradient bg(w * 0.5, h * 0.45, std::max(w, h) * 0.75);
    bg.setColorAt(0.0, QColor(20, 58, 40));
    bg.setColorAt(0.55, QColor(8, 26, 18));
    bg.setColorAt(1.0, QColor(3, 9, 7));
    p.fillRect(rect(), bg);

    // floating data particles
    p.setPen(Qt::NoPen);
    for (int i = 0; i < m_particles.size(); ++i) {
        const Particle &pt = m_particles[i];
        double y = h - std::fmod(m_time * pt.speed * h + pt.phase * h, double(h));
        double x = pt.x * w + 12.0 * std::sin(m_time * 0.8 + pt.phase * 5.0);
        double a = 0.25 + 0.25 * std::sin(m_time * 2.0 + pt.phase * 9.0);
        QColor c = (i % 3 == 0) ? MINT : GOLD;
        c.setAlphaF(std::max(0.05, a));
        p.setBrush(c);
        p.drawEllipse(QPointF(x, y), pt.size, pt.size);
    }

    // ---------- scene setup ----------
    const double yaw = m_userYaw + 0.30 * std::sin(m_time * 0.45);
    const double pitch = m_userPitch + 0.04 * std::sin(m_time * 0.3);

    Renderer R;
    R.cyaw = std::cos(yaw);
    R.syaw = std::sin(yaw);
    R.cpit = std::cos(pitch);
    R.spit = std::sin(pitch);
    R.f = std::min(w * 0.92, h * 2.0) * m_zoom;
    R.cx = w * 0.5;
    R.cy = h * 0.52;
    R.camDist = 24.0;

    const double W = 16.0, H = 4.4, T = 0.25, modX = 2.5;
    auto M = [modX](double x, double y, double z) { return QVector3D(float(modX + x), float(y), float(z)); };

    // ---------- floor grid ----------
    {
        p.setPen(QPen(QColor(61, 220, 151, 30), 1));
        const double fy = -3.2;
        for (double x = -16; x <= 16; x += 2) {
            QPointF a, b; double za, zb;
            if (R.project(QVector3D(float(x), float(fy), -8.f), a, za) &&
                R.project(QVector3D(float(x), float(fy), 10.f), b, zb))
                p.drawLine(a, b);
        }
        for (double z = -8; z <= 10; z += 2) {
            QPointF a, b; double za, zb;
            if (R.project(QVector3D(-16.f, float(fy), float(z)), a, za) &&
                R.project(QVector3D(16.f, float(fy), float(z)), b, zb))
                p.drawLine(a, b);
        }
    }

    // ---------- timeline of the current step ----------
    const bool replace = m_fault && m_victimPage >= 0;
    double evS = 0.12, evE = 0.45, inS = 0.42, inE = 0.78, sw = 0.78;
    if (!replace) { inS = 0.0; inE = 0.7; sw = 0.7; }
    const bool animating = m_t < 1.0;

    const double slotW = (W - 2.4) / m_frames;
    auto chipX = [&](int i) { return -W / 2 + 1.2 + slotW * (i + 0.5); };
    const double chipW = std::min(2.4, slotW * 0.82), chipH = 2.0, chipT = 0.34, chipY = 0.35;

    const QVector3D diskC(-9.5f, -0.4f, 0.f);
    const QVector3D tokenStart(diskC.x() + 1.9f, diskC.y() + 0.3f, 0.9f);

    // ---------- PCB ----------
    R.addBox(M(0, 0, 0), QVector3D(float(W), float(H), float(T)), PCB, 0);

    // gold fingers
    for (int i = 0; i < 28; ++i) {
        double x = -7.5 + i * 0.54;
        if (x > -2.3 && x < -1.5) continue;   // notch
        R.addBox(M(x, -H / 2 + 0.35, T / 2 + 0.02), QVector3D(0.34f, 0.62f, 0.04f), GOLD, 1);
    }

    // LED bar (state colour)
    QColor stateCol = GOLD;
    if (m_touched >= 0) stateCol = m_fault ? QColor(255, 120, 40) : MINT;
    for (int i = 0; i < 14; ++i) {
        double b = 0.35 + 0.65 * (0.5 + 0.5 * std::sin(m_time * 3.0 - i * 0.6));
        R.addBox(M(-6.5 + i * 1.0, H / 2 - 0.22, T / 2 + 0.04), QVector3D(0.82f, 0.16f, 0.08f),
                 mix(QColor(20, 24, 20), stateCol, b), 1, true);
    }

    // capacitors + silkscreen labels
    for (int i = 0; i <= m_frames; ++i)
        R.addBox(M(-W / 2 + 1.2 + slotW * i, -1.2, T / 2 + 0.06), QVector3D(0.22f, 0.4f, 0.12f),
                 QColor(165, 130, 78), 1);
    for (int i = 0; i < m_frames; ++i)
        R.addText(M(chipX(i), -1.02, T / 2 + 0.01), QStringLiteral("F%1").arg(i), 0.38,
                  QColor(190, 205, 190, 170), 1);

    // ---------- chips (physical frames) ----------
    for (int i = 0; i < m_frames; ++i) {
        const bool isT = (i == m_touched);
        double lift = 0.0, flash = 0.0;
        QColor fcol = GOLD;

        if (isT && animating) {
            if (replace) {
                double up = ease(m_t / 0.15);
                double down = ease((m_t - sw) / (1.0 - sw));
                lift = 1.7 * (up - down);
                if (m_t < sw) {
                    flash = ease(m_t / 0.15) * (1.0 - 0.6 * ease((m_t - 0.3) / 0.45));
                    fcol = REDC;
                } else {
                    flash = 1.0 - (m_t - sw) / (1.0 - sw);
                    fcol = GOLD;
                }
            } else if (m_fault) {
                if (m_t > sw) { flash = 1.0 - (m_t - sw) / (1.0 - sw); fcol = GOLD; }
            } else {
                flash = std::sin(kPi * m_t) * 0.9;
                fcol = MINT;
            }
        }

        int shown = m_cur.value(i, -1);
        if (isT && m_fault && animating && m_t < sw) shown = m_prev.value(i, -1);

        QColor base = shown >= 0 ? CHIPC : QColor(14, 16, 18);
        QColor col = mix(base, fcol, flash * 0.65);
        QColor lcol = shown >= 0 ? GOLD : QColor(70, 78, 70);
        if (flash > 0) lcol = mix(GOLD, QColor(255, 255, 255), flash);
        QString label = shown >= 0 ? QStringLiteral("P%1").arg(shown) : QStringLiteral("--");

        const double cy0 = chipY + lift;
        R.addBox(M(chipX(i), cy0, T / 2 + chipT / 2 + 0.01),
                 QVector3D(float(chipW), float(chipH), float(chipT)), col, 2, false, label, 0.8, lcol);

        QPointF sp; double zc;
        if (R.project(M(chipX(i), cy0, T / 2 + chipT + 0.02), sp, zc)) {
            if (flash > 0.02) {
                QColor g = fcol; g.setAlpha(int(150 * flash));
                R.glows.push_back({ sp, chipW * 2.0 * R.f / zc, g });
            } else if (isT && !animating) {
                QColor g = m_fault ? GOLD : MINT;
                g.setAlpha(int(35 + 30 * std::sin(m_time * 3.0)));
                R.glows.push_back({ sp, chipW * 1.7 * R.f / zc, g });
            }
        }

        // clock reference-bit LEDs and hand marker
        if (m_clockMode && i < m_refBits.size() && m_cur.value(i, -1) >= 0) {
            bool on = m_refBits[i] != 0;
            double ly = cy0 + chipH / 2 + 0.32;
            R.addBox(M(chipX(i), ly, T / 2 + 0.2), QVector3D(0.3f, 0.3f, 0.3f),
                     on ? GOLD : QColor(70, 56, 30), 2, true);
            if (i == m_hand)
                R.addBox(M(chipX(i), ly + 0.55 + 0.08 * std::sin(m_time * 5.0), T / 2 + 0.2),
                         QVector3D(0.24f, 0.24f, 0.24f), MINT, 2, true);
        }
    }

    // ---------- disk (backing store) ----------
    R.addBox(diskC, QVector3D(3.0f, 3.6f, 1.7f), QColor(38, 48, 60), 2, false, "DISK", 0.6, GOLD);
    if (m_fault && animating) {
        QPointF sp; double zc;
        if (R.project(QVector3D(diskC.x(), diskC.y(), 0.9f), sp, zc)) {
            QColor g = MINT; g.setAlpha(int(70 + 60 * std::sin(m_time * 10.0)));
            R.glows.push_back({ sp, 2.6 * R.f / zc, g });
        }
    }

    // ---------- flying page tokens ----------
    if (m_fault && m_touched >= 0 && animating) {
        const double chipTargetY = chipY + (replace ? 1.7 : 0.0) + 0.2;
        const QVector3D target = M(chipX(m_touched), chipTargetY, T / 2 + chipT + 0.35);

        auto fly = [&](const QVector3D &a, const QVector3D &b, double e, const QColor &col,
                       const QString &txt, const QColor &tcol) {
            QVector3D pos = a + (b - a) * float(e);
            float arc = float(std::sin(kPi * e));
            pos += QVector3D(0.f, 2.6f * arc, 0.3f * arc);
            R.addBox(pos, QVector3D(0.9f, 1.2f, 0.22f), col, 2, true, txt, 0.55, tcol);
            QPointF sp; double zc;
            if (R.project(pos, sp, zc)) {
                QColor g = col; g.setAlpha(120);
                R.glows.push_back({ sp, 1.6 * R.f / zc, g });
            }
        };

        if (replace && m_t >= evS && m_t < evE)
            fly(target, tokenStart, ease((m_t - evS) / (evE - evS)), REDC,
                QStringLiteral("P%1").arg(m_victimPage), QColor(255, 255, 255));
        if (m_t >= inS && m_t < inE)
            fly(tokenStart, target, ease((m_t - inS) / (inE - inS)), GOLD,
                QStringLiteral("P%1").arg(m_page), QColor(25, 25, 25));

        // animated data bus between disk and RAM
        QPointF a, b; double za, zb;
        if (R.project(QVector3D(diskC.x() + 1.6f, -0.4f, 0.4f), a, za) &&
            R.project(QVector3D(float(modX - W / 2), -0.4f, 0.4f), b, zb)) {
            QPen pen(QColor(222, 176, 64, 110), 2, Qt::DotLine);
            pen.setDashOffset(-m_time * 8.0);
            p.setPen(pen);
            p.drawLine(a, b);
        }
    }

    // ---------- draw faces (painter's algorithm) ----------
    std::stable_sort(R.faces.begin(), R.faces.end(), [](const Face &a, const Face &b) {
        if (a.layer != b.layer) return a.layer < b.layer;
        return a.depth > b.depth;
    });

    QFont lf("Consolas");
    lf.setStyleHint(QFont::Monospace);
    lf.setBold(true);
    for (const Face &fc : R.faces) {
        if (!fc.poly.isEmpty()) {
            p.setBrush(fc.col);
            p.setPen(QPen(fc.edge, 0.8));
            p.drawPolygon(fc.poly);
        }
        if (!fc.label.isEmpty()) {
            lf.setPixelSize(std::max(6, int(fc.lpx)));
            p.setFont(lf);
            p.setPen(fc.lcol);
            p.drawText(QRectF(fc.lpos.x() - 150, fc.lpos.y() - 60, 300, 120), Qt::AlignCenter, fc.label);
        }
    }

    // ---------- glows ----------
    p.setCompositionMode(QPainter::CompositionMode_Plus);
    p.setPen(Qt::NoPen);
    for (const Glow &g : R.glows) {
        QRadialGradient rg(g.pos, g.r);
        QColor c0 = g.col, c1 = g.col;
        c1.setAlpha(0);
        rg.setColorAt(0.0, c0);
        rg.setColorAt(1.0, c1);
        p.setBrush(rg);
        p.drawEllipse(g.pos, g.r, g.r);
    }
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);

    // ---------- HUD ----------
    QFont hf("Consolas", 10);
    hf.setStyleHint(QFont::Monospace);
    hf.setBold(true);
    p.setFont(hf);
    p.setPen(GOLD);
    p.drawText(QRectF(14, 8, w - 28, 22), Qt::AlignLeft | Qt::AlignVCenter,
               QStringLiteral("VIRTUAL RAM  |  %1 PHYSICAL FRAMES").arg(m_frames));

    QColor sc = (m_touched < 0) ? QColor(190, 205, 190) : (m_fault ? QColor(255, 140, 80) : MINT);
    p.setPen(sc);
    QFont sf("Consolas", 10);
    sf.setStyleHint(QFont::Monospace);
    p.setFont(sf);
    p.drawText(QRectF(14, h - 34, w - 28, 24), Qt::AlignLeft | Qt::AlignVCenter,
               p.fontMetrics().elidedText(m_status, Qt::ElideRight, w - 28));

    p.setPen(QColor(190, 205, 190, 110));
    QFont hint("Consolas", 8);
    p.setFont(hint);
    p.drawText(QRectF(14, 28, w - 28, 18), Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("drag: rotate  |  wheel: zoom  |  double-click: reset view"));
}
