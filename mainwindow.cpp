#include "mainwindow.h"

#include "comparewidget.h"
#include "ram3dwidget.h"

#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace {

struct Preset {
    const char *name;
    const char *refs;
    int frames;
};

const Preset kPresets[] = {
    { "Classic textbook (20 refs)", "7 0 1 2 0 3 0 4 2 3 0 3 2 1 2 0 1 7 0 1", 3 },
    { "Belady's anomaly (FIFO, try 3 vs 4 frames)", "1 2 3 4 1 2 5 1 2 3 4 5", 3 },
    { "Cyclic scan (LRU/FIFO thrash, MRU wins)", "1 2 3 4 1 2 3 4 1 2 3 4 1 2 3 4", 3 },
    { "Locality heavy", "1 2 3 1 2 3 1 2 4 1 2 4 5 1 2 5 6 1 2 6", 4 },
};

} // namespace

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("RAMSim - Virtual Memory Management Simulator"));
    resize(1500, 900);
    buildUi();
    applyStyle();
    loadPreset(0);
}

Algo MainWindow::currentAlgo() const
{
    return static_cast<Algo>(m_algoCombo->currentData().toInt());
}

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    setCentralWidget(central);
    auto *root = new QHBoxLayout(central);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(12);

    // ================= left control panel =================
    auto *left = new QFrame;
    left->setObjectName("panel");
    left->setFixedWidth(330);
    auto *lv = new QVBoxLayout(left);
    lv->setContentsMargins(14, 14, 14, 14);
    lv->setSpacing(10);

    auto *title = new QLabel(QStringLiteral("RAMSIM"));
    title->setObjectName("title");
    auto *subtitle = new QLabel(QStringLiteral("Virtual Memory Management Simulator"));
    subtitle->setObjectName("subtitle");
    lv->addWidget(title);
    lv->addWidget(subtitle);

    // --- algorithm ---
    auto *gAlgo = new QGroupBox(QStringLiteral("PAGE REPLACEMENT ALGORITHM"));
    auto *ga = new QVBoxLayout(gAlgo);
    m_algoCombo = new QComboBox;
    for (Algo a : allAlgos())
        m_algoCombo->addItem(algoName(a), static_cast<int>(a));
    m_descLabel = new QLabel;
    m_descLabel->setWordWrap(true);
    m_descLabel->setObjectName("desc");
    ga->addWidget(m_algoCombo);
    ga->addWidget(m_descLabel);
    lv->addWidget(gAlgo);

    // --- workload ---
    auto *gWork = new QGroupBox(QStringLiteral("WORKLOAD"));
    auto *gw = new QGridLayout(gWork);
    m_presetCombo = new QComboBox;
    for (const Preset &pr : kPresets)
        m_presetCombo->addItem(QString::fromLatin1(pr.name));
    m_refEdit = new QLineEdit;
    m_refEdit->setPlaceholderText(QStringLiteral("page reference string, e.g. 7 0 1 2 0 3"));
    m_framesSpin = new QSpinBox;
    m_framesSpin->setRange(1, 8);
    m_framesSpin->setValue(3);
    m_lenSpin = new QSpinBox;
    m_lenSpin->setRange(5, 60);
    m_lenSpin->setValue(24);
    m_rangeSpin = new QSpinBox;
    m_rangeSpin->setRange(2, 20);
    m_rangeSpin->setValue(7);
    auto *randBtn = new QPushButton(QStringLiteral("Generate random"));
    m_msgLabel = new QLabel;
    m_msgLabel->setObjectName("msg");
    m_msgLabel->setWordWrap(true);

    gw->addWidget(new QLabel(QStringLiteral("Preset")), 0, 0);
    gw->addWidget(m_presetCombo, 0, 1);
    gw->addWidget(new QLabel(QStringLiteral("Reference")), 1, 0);
    gw->addWidget(m_refEdit, 1, 1);
    gw->addWidget(new QLabel(QStringLiteral("Frames")), 2, 0);
    gw->addWidget(m_framesSpin, 2, 1);
    gw->addWidget(new QLabel(QStringLiteral("Length")), 3, 0);
    gw->addWidget(m_lenSpin, 3, 1);
    gw->addWidget(new QLabel(QStringLiteral("Pages 0..")), 4, 0);
    gw->addWidget(m_rangeSpin, 4, 1);
    gw->addWidget(randBtn, 5, 0, 1, 2);
    gw->addWidget(m_msgLabel, 6, 0, 1, 2);
    gw->setColumnStretch(1, 1);
    lv->addWidget(gWork);

    // --- playback ---
    auto *gPlay = new QGroupBox(QStringLiteral("PLAYBACK"));
    auto *gp = new QVBoxLayout(gPlay);
    auto *row = new QHBoxLayout;
    auto *resetBtn = new QPushButton(QStringLiteral("Reset"));
    auto *prevBtn = new QPushButton(QStringLiteral("<"));
    m_playBtn = new QPushButton(QStringLiteral("Play"));
    m_playBtn->setObjectName("primary");
    auto *nextBtn = new QPushButton(QStringLiteral(">"));
    auto *endBtn = new QPushButton(QStringLiteral("End"));
    prevBtn->setFixedWidth(40);
    nextBtn->setFixedWidth(40);
    row->addWidget(resetBtn);
    row->addWidget(prevBtn);
    row->addWidget(m_playBtn, 1);
    row->addWidget(nextBtn);
    row->addWidget(endBtn);
    m_speedSlider = new QSlider(Qt::Horizontal);
    m_speedSlider->setRange(1, 10);
    m_speedSlider->setValue(4);
    auto *srow = new QHBoxLayout;
    srow->addWidget(new QLabel(QStringLiteral("Speed")));
    srow->addWidget(m_speedSlider, 1);
    gp->addLayout(row);
    gp->addLayout(srow);
    lv->addWidget(gPlay);
    lv->addStretch(1);

    // ================= right side =================
    auto *right = new QVBoxLayout;
    right->setSpacing(12);

    m_ram = new Ram3DWidget;
    m_ram->setObjectName("ram");
    right->addWidget(m_ram, 6);

    m_table = new QTableWidget;
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionMode(QAbstractItemView::NoSelection);
    m_table->setFocusPolicy(Qt::NoFocus);
    m_table->horizontalHeader()->setDefaultSectionSize(40);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    m_table->verticalHeader()->setDefaultSectionSize(26);
    m_table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    right->addWidget(m_table, 3);

    auto *bottom = new QHBoxLayout;
    bottom->setSpacing(12);

    auto *stats = new QFrame;
    stats->setObjectName("panel");
    auto *sg = new QGridLayout(stats);
    sg->setContentsMargins(14, 10, 14, 10);
    auto addStat = [&](int r, const QString &name) {
        auto *k = new QLabel(name);
        k->setObjectName("statKey");
        auto *v = new QLabel(QStringLiteral("-"));
        v->setObjectName("statVal");
        v->setAlignment(Qt::AlignRight);
        sg->addWidget(k, r, 0);
        sg->addWidget(v, r, 1);
        return v;
    };
    m_stepVal = addStat(0, QStringLiteral("STEP"));
    m_faultVal = addStat(1, QStringLiteral("PAGE FAULTS"));
    m_hitVal = addStat(2, QStringLiteral("HITS"));
    m_faultRatioVal = addStat(3, QStringLiteral("FAULT RATE"));
    m_hitRatioVal = addStat(4, QStringLiteral("HIT RATE"));
    stats->setFixedWidth(230);
    bottom->addWidget(stats);

    auto *cmpFrame = new QFrame;
    cmpFrame->setObjectName("panel");
    auto *cl = new QVBoxLayout(cmpFrame);
    cl->setContentsMargins(10, 8, 10, 8);
    m_compare = new CompareWidget;
    cl->addWidget(m_compare);
    bottom->addWidget(cmpFrame, 1);

    m_log = new QPlainTextEdit;
    m_log->setReadOnly(true);
    m_log->setMinimumWidth(380);
    bottom->addWidget(m_log, 1);

    right->addLayout(bottom, 3);

    root->addWidget(left);
    root->addLayout(right, 1);

    // ================= connections =================
    connect(m_algoCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] {
        m_descLabel->setText(algoDescription(currentAlgo()));
        if (!m_loading) rebuild();
    });
    connect(m_framesSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, [this] {
        if (!m_loading) rebuild();
    });
    connect(m_refEdit, &QLineEdit::editingFinished, this, [this] {
        if (!m_loading) rebuild();
    });
    connect(m_presetCombo, QOverload<int>::of(&QComboBox::activated), this, [this](int i) { loadPreset(i); });
    connect(randBtn, &QPushButton::clicked, this, [this] { randomize(); });

    connect(resetBtn, &QPushButton::clicked, this, [this] {
        stopPlay();
        showStep(-1, false);
    });
    connect(prevBtn, &QPushButton::clicked, this, [this] {
        stopPlay();
        if (m_cur >= 0) showStep(m_cur - 1, false);
    });
    connect(nextBtn, &QPushButton::clicked, this, [this] {
        stopPlay();
        if (m_cur + 1 < m_result.steps.size()) showStep(m_cur + 1, true);
    });
    connect(endBtn, &QPushButton::clicked, this, [this] {
        stopPlay();
        if (!m_result.steps.isEmpty()) showStep(m_result.steps.size() - 1, false);
    });
    connect(m_playBtn, &QPushButton::clicked, this, [this] { togglePlay(); });
    connect(m_speedSlider, &QSlider::valueChanged, this, [this](int v) { m_ram->setSpeed(0.25 * v); });
    m_ram->setSpeed(0.25 * m_speedSlider->value());

    connect(m_ram, &Ram3DWidget::animationFinished, this, [this] {
        if (!m_playing) return;
        const int delay = int(260.0 / (0.25 * m_speedSlider->value()));
        QTimer::singleShot(delay, this, [this] { advance(); });
    });

    m_descLabel->setText(algoDescription(currentAlgo()));
}

void MainWindow::applyStyle()
{
    setStyleSheet(R"(
QMainWindow, QWidget { background: #07140e; color: #d8e6dc; font-family: "Segoe UI", "Inter", sans-serif; font-size: 13px; }
QFrame#panel { background: #0c2117; border: 1px solid #1c4a33; border-radius: 10px; }
QLabel { background: transparent; }
QLabel#title { color: #deb040; font-size: 30px; font-weight: 800; letter-spacing: 6px; }
QLabel#subtitle { color: #3ddc97; font-size: 11px; letter-spacing: 1px; }
QLabel#desc { color: #a9c0b2; font-size: 12px; }
QLabel#msg { color: #ff8a5c; font-size: 11px; }
QLabel#statKey { color: #8fb09c; font-size: 11px; letter-spacing: 1px; }
QLabel#statVal { color: #deb040; font-size: 18px; font-weight: 700; font-family: Consolas, monospace; }
QGroupBox { border: 1px solid #1c4a33; border-radius: 8px; margin-top: 14px; padding: 12px 8px 8px 8px; background: #0a1c13; }
QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 6px; color: #deb040; font-size: 11px; font-weight: 700; letter-spacing: 1px; }
QComboBox, QLineEdit, QSpinBox { background: #050f0a; border: 1px solid #25644a; border-radius: 6px; padding: 5px 8px; color: #e8f2ea; selection-background-color: #deb040; selection-color: #0b0b0b; }
QComboBox:hover, QLineEdit:focus, QSpinBox:focus { border-color: #deb040; }
QComboBox QAbstractItemView { background: #0a1c13; border: 1px solid #deb040; selection-background-color: #1c5c40; color: #e8f2ea; }
QPushButton { background: #12352a; border: 1px solid #25644a; border-radius: 6px; padding: 7px 10px; color: #e8f2ea; font-weight: 600; }
QPushButton:hover { background: #1a4a3a; border-color: #3ddc97; }
QPushButton:pressed { background: #0c261c; }
QPushButton#primary { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #f0c860, stop:1 #b8892a); color: #1a1405; border: 1px solid #f0c860; }
QPushButton#primary:hover { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, stop:0 #ffe08a, stop:1 #cc9a32); }
QSlider::groove:horizontal { height: 6px; background: #050f0a; border-radius: 3px; border: 1px solid #25644a; }
QSlider::sub-page:horizontal { background: #deb040; border-radius: 3px; }
QSlider::handle:horizontal { width: 16px; margin: -6px 0; border-radius: 8px; background: #3ddc97; border: 1px solid #0c261c; }
QTableWidget { background: #07140e; gridline-color: #17402d; border: 1px solid #1c4a33; border-radius: 8px; font-family: Consolas, monospace; font-weight: 600; }
QHeaderView::section { background: #0c2117; color: #deb040; border: 1px solid #17402d; padding: 2px; font-weight: 700; }
QTableCornerButton::section { background: #0c2117; border: 1px solid #17402d; }
QPlainTextEdit { background: #050f0a; border: 1px solid #1c4a33; border-radius: 8px; color: #b8d0c0; font-family: Consolas, monospace; font-size: 12px; padding: 6px; }
QScrollBar:vertical { background: #07140e; width: 10px; }
QScrollBar::handle:vertical { background: #25644a; border-radius: 5px; min-height: 24px; }
QScrollBar:horizontal { background: #07140e; height: 10px; }
QScrollBar::handle:horizontal { background: #25644a; border-radius: 5px; min-width: 24px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
)");
}

void MainWindow::loadPreset(int index)
{
    if (index < 0 || index >= int(sizeof(kPresets) / sizeof(kPresets[0]))) return;
    m_loading = true;
    m_presetCombo->setCurrentIndex(index);
    m_refEdit->setText(QString::fromLatin1(kPresets[index].refs));
    m_framesSpin->setValue(kPresets[index].frames);
    m_loading = false;
    rebuild();
}

void MainWindow::randomize()
{
    const int len = m_lenSpin->value();
    const int range = m_rangeSpin->value();
    QVector<int> refs;
    auto *rng = QRandomGenerator::global();
    for (int i = 0; i < len; ++i) {
        if (i >= 3 && rng->generateDouble() < 0.55)
            refs.push_back(refs[i - 1 - int(rng->bounded(3))]);   // temporal locality
        else
            refs.push_back(int(rng->bounded(range + 1)));
    }
    QStringList parts;
    for (int r : refs) parts << QString::number(r);
    m_loading = true;
    m_refEdit->setText(parts.join(' '));
    m_loading = false;
    rebuild();
}

bool MainWindow::parseRefs()
{
    QVector<int> refs;
    const QStringList toks = m_refEdit->text().split(QRegularExpression("[^0-9]+"), Qt::SkipEmptyParts);
    for (const QString &t : toks) {
        bool ok = false;
        int v = t.toInt(&ok);
        if (ok && v >= 0 && v <= 99)
            refs.push_back(v);
    }
    if (refs.isEmpty()) {
        m_msgLabel->setText(QStringLiteral("Enter at least one page number (0-99)."));
        return false;
    }
    if (refs.size() > 60) {
        refs.resize(60);
        m_msgLabel->setText(QStringLiteral("Reference string trimmed to 60 entries."));
    } else {
        m_msgLabel->clear();
    }
    m_refs = refs;
    return true;
}

void MainWindow::rebuild()
{
    stopPlay();
    if (!parseRefs()) return;

    const int n = m_framesSpin->value();
    m_result = simulate(currentAlgo(), m_refs, n);

    QVector<QPair<QString, int>> items;
    int selected = 0, k = 0;
    for (Algo a : allAlgos()) {
        items.push_back({ algoShort(a), simulate(a, m_refs, n).faults });
        if (a == currentAlgo()) selected = k;
        ++k;
    }
    m_compare->setData(items, selected, int(m_refs.size()));

    m_table->clear();
    m_table->setRowCount(n + 2);
    m_table->setColumnCount(int(m_refs.size()));
    QStringList vh;
    vh << QStringLiteral("REF");
    for (int i = 0; i < n; ++i) vh << QStringLiteral("F%1").arg(i);
    vh << QStringLiteral("RESULT");
    m_table->setVerticalHeaderLabels(vh);
    QStringList hh;
    for (int i = 0; i < m_refs.size(); ++i) hh << QString::number(i + 1);
    m_table->setHorizontalHeaderLabels(hh);
    for (int r = 0; r < n + 2; ++r)
        for (int c = 0; c < m_refs.size(); ++c) {
            auto *it = new QTableWidgetItem;
            it->setTextAlignment(Qt::AlignCenter);
            m_table->setItem(r, c, it);
        }

    m_ram->setFrameCount(n);
    m_ram->setClockMode(currentAlgo() == Algo::CLOCK);
    m_cur = -1;
    showStep(-1, false);
}

void MainWindow::showStep(int idx, bool animate)
{
    if (idx < -1 || idx >= m_result.steps.size()) return;
    m_cur = idx;
    const int n = m_framesSpin->value();
    if (idx < 0) {
        m_ram->clearState();
    } else {
        QVector<int> prev(n, -1);
        if (idx > 0) prev = m_result.steps[idx - 1].frames;
        m_ram->applyStep(prev, m_result.steps[idx], animate);
    }
    refreshTable();
    refreshStats();
    refreshLog();
}

void MainWindow::refreshTable()
{
    const int n = m_framesSpin->value();
    const QColor faultBg(112, 40, 34), hitBg(22, 92, 60), filledBg(18, 40, 30), emptyBg(7, 20, 14);
    const QColor touchFault(168, 128, 30), touchHit(36, 150, 96);

    for (int c = 0; c < m_refs.size(); ++c) {
        const bool shown = c <= m_cur;
        const Step *st = shown ? &m_result.steps[c] : nullptr;

        auto setCell = [&](int r, const QString &txt, const QColor &bg, const QColor &fg) {
            QTableWidgetItem *it = m_table->item(r, c);
            it->setText(txt);
            it->setBackground(bg);
            it->setForeground(fg);
        };

        setCell(0, QString::number(m_refs[c]), shown ? (st->fault ? faultBg : hitBg) : emptyBg,
                QColor(240, 246, 240));
        for (int f = 0; f < n; ++f) {
            if (!shown) { setCell(1 + f, QString(), emptyBg, Qt::white); continue; }
            const int pg = st->frames[f];
            QColor bg = pg >= 0 ? filledBg : emptyBg;
            QColor fg(222, 176, 64);
            if (f == st->frameTouched) {
                bg = st->fault ? touchFault : touchHit;
                fg = st->fault ? QColor(20, 16, 4) : QColor(255, 255, 255);
            }
            setCell(1 + f, pg >= 0 ? QString::number(pg) : QString(), bg, fg);
        }
        if (shown)
            setCell(n + 1, st->fault ? QStringLiteral("F") : QStringLiteral("H"),
                    st->fault ? faultBg : hitBg, QColor(255, 255, 255));
        else
            setCell(n + 1, QString(), emptyBg, Qt::white);
    }
    if (m_cur >= 0)
        m_table->scrollToItem(m_table->item(0, m_cur), QAbstractItemView::EnsureVisible);
}

void MainWindow::refreshStats()
{
    int faults = 0, hits = 0;
    for (int i = 0; i <= m_cur && i < m_result.steps.size(); ++i)
        (m_result.steps[i].fault ? faults : hits)++;
    const int done = faults + hits;
    m_stepVal->setText(QStringLiteral("%1 / %2").arg(std::max(0, m_cur + 1)).arg(m_refs.size()));
    m_faultVal->setText(QString::number(faults));
    m_hitVal->setText(QString::number(hits));
    if (done > 0) {
        m_faultRatioVal->setText(QStringLiteral("%1%").arg(100.0 * faults / done, 0, 'f', 1));
        m_hitRatioVal->setText(QStringLiteral("%1%").arg(100.0 * hits / done, 0, 'f', 1));
    } else {
        m_faultRatioVal->setText(QStringLiteral("-"));
        m_hitRatioVal->setText(QStringLiteral("-"));
    }
}

void MainWindow::refreshLog()
{
    QStringList lines;
    for (int i = 0; i <= m_cur && i < m_result.steps.size(); ++i)
        lines << QStringLiteral("[%1] %2").arg(i + 1, 2).arg(m_result.steps[i].note);
    m_log->setPlainText(lines.join('\n'));
    m_log->verticalScrollBar()->setValue(m_log->verticalScrollBar()->maximum());
}

void MainWindow::stopPlay()
{
    m_playing = false;
    if (m_playBtn) m_playBtn->setText(QStringLiteral("Play"));
}

void MainWindow::togglePlay()
{
    if (m_playing) {
        stopPlay();
        return;
    }
    if (m_result.steps.isEmpty()) return;
    if (m_cur >= m_result.steps.size() - 1)
        showStep(-1, false);
    m_playing = true;
    m_playBtn->setText(QStringLiteral("Pause"));
    advance();
}

void MainWindow::advance()
{
    if (!m_playing) return;
    if (m_cur + 1 >= m_result.steps.size()) {
        stopPlay();
        return;
    }
    showStep(m_cur + 1, true);
}
