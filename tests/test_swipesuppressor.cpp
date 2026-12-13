// SPDX-License-Identifier: GPL-2.0-or-later
//
// Unit tests for the swipe decision logic. Each test mirrors an event
// sequence KWin can deliver to SwipeFilter.

#include "swipesuppressor.h"

#include <QTest>

using KWinTouchpadFilter::SwipeSuppressor;

static_assert(SwipeSuppressor::MinimumFingers == 3,
              "threshold must match KWin's GlobalShortcutFilter (>= 3 fingers)");

class TestSwipeSuppressor : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void startsIdle()
    {
        SwipeSuppressor s;
        QVERIFY(!s.isSuppressing());
    }

    void fullSequenceIsSwallowed_data()
    {
        QTest::addColumn<int>("fingers");
        QTest::newRow("3 fingers") << 3;
        QTest::newRow("4 fingers") << 4;
        QTest::newRow("5 fingers") << 5;
    }
    void fullSequenceIsSwallowed()
    {
        QFETCH(int, fingers);
        SwipeSuppressor s;
        QVERIFY(s.begin(fingers));
        QVERIFY(s.update());
        QVERIFY(s.update());
        QVERIFY(s.end());
        QVERIFY(!s.isSuppressing());
    }

    void belowThresholdPassesThrough_data()
    {
        QTest::addColumn<int>("fingers");
        QTest::newRow("0 fingers") << 0;
        QTest::newRow("1 finger") << 1;
        QTest::newRow("2 fingers") << 2;
    }
    void belowThresholdPassesThrough()
    {
        QFETCH(int, fingers);
        SwipeSuppressor s;
        QVERIFY(!s.begin(fingers));
        QVERIFY(!s.update());
        QVERIFY(!s.end());
        QVERIFY(!s.isSuppressing());
    }

    void cancelledSequenceIsSwallowedAndResets()
    {
        SwipeSuppressor s;
        QVERIFY(s.begin(3));
        QVERIFY(s.update());
        QVERIFY(s.cancel());
        QVERIFY(!s.isSuppressing());
        // Events after the cancel belong to no sequence and pass through.
        QVERIFY(!s.update());
        QVERIFY(!s.end());
    }

    void orphanEventsPassThrough()
    {
        // Seen when the effect is enabled in the middle of a swipe: KWin
        // already started the gesture, so the rest of it must reach KWin.
        SwipeSuppressor s;
        QVERIFY(!s.update());
        QVERIFY(!s.end());
        QVERIFY(!s.cancel());
    }

    void eventsAfterEndPassThrough()
    {
        SwipeSuppressor s;
        QVERIFY(s.begin(4));
        QVERIFY(s.end());
        QVERIFY(!s.update());
        QVERIFY(!s.end());
    }

    void consecutiveSequencesAreIndependent()
    {
        SwipeSuppressor s;
        QVERIFY(s.begin(3));
        QVERIFY(s.end());
        QVERIFY(!s.begin(2));
        QVERIFY(!s.update());
        QVERIFY(!s.end());
        QVERIFY(s.begin(4));
        QVERIFY(s.update());
        QVERIFY(s.cancel());
    }

    void beginWithoutEndStartsNewSequence()
    {
        // A begin always re-evaluates, even if the previous sequence never
        // finished, so a lost end/cancel cannot leave the filter stuck.
        SwipeSuppressor s;
        QVERIFY(s.begin(3));
        QVERIFY(!s.begin(2));
        QVERIFY(!s.update());
        QVERIFY(s.begin(3));
        QVERIFY(s.update());
    }
};

QTEST_GUILESS_MAIN(TestSwipeSuppressor)

#include "test_swipesuppressor.moc"
