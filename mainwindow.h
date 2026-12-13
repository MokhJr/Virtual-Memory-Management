#pragma once
#include <QMainWindow>
#include <QVector>

#include "algorithms.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSlider;
class QSpinBox;
class QTableWidget;
class Ram3DWidget;
class CompareWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void buildUi();
    void applyStyle();
    void loadPreset(int index);
    bool parseRefs();
    void rebuild();
    void showStep(int idx, bool animate);
    void refreshTable();
    void refreshStats();
    void refreshLog();
    void stopPlay();
    void togglePlay();
    void advance();
    void randomize();
    Algo currentAlgo() const;

    // controls
    QComboBox *m_algoCombo = nullptr;
    QComboBox *m_presetCombo = nullptr;
    QLabel *m_descLabel = nullptr;
    QLineEdit *m_refEdit = nullptr;
    QSpinBox *m_framesSpin = nullptr;
    QSpinBox *m_lenSpin = nullptr;
    QSpinBox *m_rangeSpin = nullptr;
    QSlider *m_speedSlider = nullptr;
    QPushButton *m_playBtn = nullptr;
    QLabel *m_msgLabel = nullptr;

    // views
    Ram3DWidget *m_ram = nullptr;
    QTableWidget *m_table = nullptr;
    CompareWidget *m_compare = nullptr;
    QPlainTextEdit *m_log = nullptr;
    QLabel *m_stepVal = nullptr, *m_faultVal = nullptr, *m_hitVal = nullptr;
    QLabel *m_hitRatioVal = nullptr, *m_faultRatioVal = nullptr;

    // state
    QVector<int> m_refs;
    SimResult m_result;
    int m_cur = -1;
    bool m_playing = false;
    bool m_loading = false;
};
