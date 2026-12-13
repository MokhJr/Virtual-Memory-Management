#pragma once
#include <QElapsedTimer>
#include <QPoint>
#include <QTimer>
#include <QVector>
#include <QWidget>

#include "algorithms.h"

// Software-rendered 3D RAM module. Each physical frame is a memory chip on the
// stick. Page hits, faults and evictions are animated (pages fly between the
// DISK block and the chips).
class Ram3DWidget : public QWidget
{
    Q_OBJECT
public:
    explicit Ram3DWidget(QWidget *parent = nullptr);

    void setFrameCount(int n);
    void clearState();
    void applyStep(const QVector<int> &prevFrames, const Step &step, bool animate);
    void setSpeed(double s) { m_speed = s; }
    void setClockMode(bool on) { m_clockMode = on; }

signals:
    void animationFinished();

protected:
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseDoubleClickEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;

private:
    struct Particle { double x, y, speed, phase, size; };

    void tick();

    int m_frames = 4;
    QVector<int> m_prev, m_cur, m_refBits;
    int m_hand = -1;
    int m_touched = -1;
    int m_victimPage = -1;
    int m_page = -1;
    bool m_fault = false;
    bool m_clockMode = false;
    QString m_status;

    double m_t = 1.0;            // animation progress 0..1
    double m_duration = 1500.0;  // ms at speed 1
    double m_speed = 1.0;
    double m_time = 0.0;         // seconds, drives idle motion

    double m_userYaw = 0.0, m_userPitch = -0.28, m_zoom = 1.0;
    bool m_dragging = false;
    QPoint m_lastPos;

    QTimer m_timer;
    QElapsedTimer m_clock;
    QVector<Particle> m_particles;
};
