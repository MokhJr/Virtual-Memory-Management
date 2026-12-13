#include "algorithms.h"

#include <limits>

QList<Algo> allAlgos()
{
    return { Algo::FIFO, Algo::LRU, Algo::OPT, Algo::CLOCK, Algo::LFU, Algo::MRU };
}

QString algoName(Algo a)
{
    switch (a) {
    case Algo::FIFO:  return QStringLiteral("FIFO (First-In First-Out)");
    case Algo::LRU:   return QStringLiteral("LRU (Least Recently Used)");
    case Algo::OPT:   return QStringLiteral("Optimal (Belady's OPT)");
    case Algo::CLOCK: return QStringLiteral("Clock (Second Chance)");
    case Algo::LFU:   return QStringLiteral("LFU (Least Frequently Used)");
    case Algo::MRU:   return QStringLiteral("MRU (Most Recently Used)");
    }
    return {};
}

QString algoShort(Algo a)
{
    switch (a) {
    case Algo::FIFO:  return QStringLiteral("FIFO");
    case Algo::LRU:   return QStringLiteral("LRU");
    case Algo::OPT:   return QStringLiteral("OPT");
    case Algo::CLOCK: return QStringLiteral("CLOCK");
    case Algo::LFU:   return QStringLiteral("LFU");
    case Algo::MRU:   return QStringLiteral("MRU");
    }
    return {};
}

QString algoDescription(Algo a)
{
    switch (a) {
    case Algo::FIFO:
        return QStringLiteral("Evicts the page that has been in memory the longest. Simple, but can evict hot pages and suffers from Belady's anomaly.");
    case Algo::LRU:
        return QStringLiteral("Evicts the page that has not been used for the longest time. Approximates OPT by looking at the past.");
    case Algo::OPT:
        return QStringLiteral("Evicts the page that will not be used for the longest time in the future. Provably minimal faults, but needs future knowledge (benchmark only).");
    case Algo::CLOCK:
        return QStringLiteral("Circular list with a reference bit. The hand clears bits (second chance) until it finds a page whose bit is 0, then evicts it.");
    case Algo::LFU:
        return QStringLiteral("Evicts the page with the lowest access count (ties broken by oldest load). Good for stable hot sets, slow to adapt.");
    case Algo::MRU:
        return QStringLiteral("Evicts the page used most recently. Counter-intuitive, but excellent for cyclic/sequential scans where LRU thrashes.");
    }
    return {};
}

SimResult simulate(Algo a, const QVector<int> &refs, int n)
{
    SimResult res;
    if (n < 1)
        return res;

    QVector<int> frames(n, -1), loadT(n, 0), lastUse(n, 0), freq(n, 0), refBit(n, 0);
    int hand = 0;
    const int INF = std::numeric_limits<int>::max();

    for (int t = 0; t < refs.size(); ++t) {
        const int page = refs[t];
        Step s;
        s.index = t;
        s.page = page;

        const int idx = frames.indexOf(page);
        if (idx >= 0) {
            // ---- HIT ----
            ++res.hits;
            lastUse[idx] = t;
            ++freq[idx];
            refBit[idx] = 1;
            s.fault = false;
            s.frameTouched = idx;
            s.note = QStringLiteral("Page %1 found in frame %2  ->  HIT").arg(page).arg(idx);
        } else {
            // ---- FAULT ----
            ++res.faults;
            s.fault = true;
            int slot = frames.indexOf(-1);
            QString why;

            if (slot >= 0) {
                why = QStringLiteral("free frame %1 used").arg(slot);
            } else {
                switch (a) {
                case Algo::FIFO: {
                    slot = 0;
                    for (int f = 1; f < n; ++f)
                        if (loadT[f] < loadT[slot]) slot = f;
                    why = QStringLiteral("oldest page in memory (loaded at step %1)").arg(loadT[slot] + 1);
                    break;
                }
                case Algo::LRU: {
                    slot = 0;
                    for (int f = 1; f < n; ++f)
                        if (lastUse[f] < lastUse[slot]) slot = f;
                    why = QStringLiteral("least recently used (last used at step %1)").arg(lastUse[slot] + 1);
                    break;
                }
                case Algo::MRU: {
                    slot = 0;
                    for (int f = 1; f < n; ++f)
                        if (lastUse[f] > lastUse[slot]) slot = f;
                    why = QStringLiteral("most recently used (last used at step %1)").arg(lastUse[slot] + 1);
                    break;
                }
                case Algo::LFU: {
                    slot = 0;
                    for (int f = 1; f < n; ++f) {
                        if (freq[f] < freq[slot] || (freq[f] == freq[slot] && loadT[f] < loadT[slot]))
                            slot = f;
                    }
                    why = QStringLiteral("least frequently used (count = %1)").arg(freq[slot]);
                    break;
                }
                case Algo::OPT: {
                    int bestNext = -1;
                    slot = 0;
                    for (int f = 0; f < n; ++f) {
                        int next = INF;
                        for (int k = t + 1; k < refs.size(); ++k) {
                            if (refs[k] == frames[f]) { next = k; break; }
                        }
                        if (next > bestNext || (next == bestNext && loadT[f] < loadT[slot])) {
                            bestNext = next;
                            slot = f;
                        }
                    }
                    why = (bestNext == INF)
                              ? QStringLiteral("never referenced again")
                              : QStringLiteral("next use is farthest away (step %1)").arg(bestNext + 1);
                    break;
                }
                case Algo::CLOCK: {
                    int sweeps = 0;
                    while (refBit[hand]) {
                        refBit[hand] = 0;           // second chance
                        hand = (hand + 1) % n;
                        ++sweeps;
                    }
                    slot = hand;
                    why = sweeps ? QStringLiteral("hand gave %1 second chance(s), then found ref bit 0").arg(sweeps)
                                 : QStringLiteral("hand found ref bit 0 immediately");
                    break;
                }
                }
                s.victimPage = frames[slot];
            }

            if (s.victimPage >= 0)
                s.note = QStringLiteral("Page %1 NOT in memory  ->  FAULT. Evict page %2 from frame %3 (%4)")
                             .arg(page).arg(s.victimPage).arg(slot).arg(why);
            else
                s.note = QStringLiteral("Page %1 NOT in memory  ->  FAULT. Loaded into %2")
                             .arg(page).arg(why);

            frames[slot] = page;
            loadT[slot] = t;
            lastUse[slot] = t;
            freq[slot] = 1;
            refBit[slot] = 1;
            s.frameTouched = slot;
            if (a == Algo::CLOCK)
                hand = (slot + 1) % n;
        }

        s.frames = frames;
        s.refBits = refBit;
        s.hand = (a == Algo::CLOCK) ? hand : -1;
        res.steps.push_back(s);
    }
    return res;
}
