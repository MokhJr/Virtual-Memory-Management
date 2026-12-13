#pragma once
#include <QList>
#include <QString>
#include <QVector>

// The six page-replacement algorithms of the simulator.
enum class Algo { FIFO, LRU, OPT, CLOCK, LFU, MRU };

// Snapshot of the system after one memory reference.
struct Step {
    int index = 0;            // position in the reference string
    int page = -1;            // referenced virtual page
    bool fault = false;       // page fault?
    QVector<int> frames;      // page held by each physical frame (-1 = empty)
    int frameTouched = -1;    // frame that was hit / (re)loaded
    int victimPage = -1;      // page evicted (-1 = none)
    QVector<int> refBits;     // reference bits (used by Clock)
    int hand = -1;            // clock hand position (-1 if not Clock)
    QString note;             // human readable explanation
};

struct SimResult {
    QVector<Step> steps;
    int faults = 0;
    int hits = 0;
};

QList<Algo> allAlgos();
QString algoName(Algo a);
QString algoShort(Algo a);
QString algoDescription(Algo a);
SimResult simulate(Algo a, const QVector<int> &refs, int frameCount);
