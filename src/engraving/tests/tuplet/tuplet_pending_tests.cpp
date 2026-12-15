/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-Studio-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2026 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <gtest/gtest.h>

#include "tuplettests.h"

using namespace mu::engraving;

//-----------------------------------------
//    pending tuplets
//     in By duration and Rhythm input, a tuplet waits for the
//     next duration, in an empty 4/4 score
//-----------------------------------------

TEST_F(Engraving_TupletTests, pendingTupletNoteValue)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // triplet, eighth: an eighth triplet with the note first
        setPendingTriplet(score, true);
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 r8 r8] r4 r2");
        EXPECT_FALSE(is.pendingTuplet());
        EXPECT_EQ(is.tick(), Fraction(1, 12));
        EXPECT_EQ(is.duration().type(), DurationType::V_EIGHTH);

        pressDuration(score, DurationType::V_EIGHTH);
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 8 8] r4 r2");

        // undoing the first note takes the tuplet away too, and the tuplet waits again
        score->undoRedo(true, nullptr);
        score->undoRedo(true, nullptr);
        score->undoRedo(true, nullptr);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
        EXPECT_TRUE(is.pendingTupletHere());

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletUndoAfterEscape)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // after Escape, undoing the first note doesn't bring the tuplet back
        setPendingTriplet(score, true);
        for (int i = 0; i < 3; ++i) {
            pressDuration(score, DurationType::V_EIGHTH);
        }
        is.forgetPendingTuplets();
        for (int i = 0; i < 3; ++i) {
            score->undoRedo(true, nullptr);
        }
        EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
        EXPECT_FALSE(is.pendingTuplet());

        // a tuplet that waits after Escape comes back
        setPendingTriplet(score, true);
        pressDuration(score, DurationType::V_EIGHTH);
        score->undoRedo(true, nullptr);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
        EXPECT_TRUE(is.pendingTupletHere());

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletUndoAfterCancelAndRedo)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        setPendingTriplet(score, true);
        pressDuration(score, DurationType::V_EIGHTH);
        score->undoRedo(true, nullptr);
        ASSERT_TRUE(is.pendingTupletHere());

        // the next undo only cancels the wait
        is.setPendingTuplet(std::nullopt);

        // after a redo, undo brings the wait back
        score->undoRedo(false, nullptr);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 r8 r8] r4 r2");
        score->undoRedo(true, nullptr);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
        EXPECT_TRUE(is.pendingTupletHere());

        // but not after Escape
        is.forgetPendingTuplets();
        is.setPendingTuplet(std::nullopt);
        score->undoRedo(false, nullptr);
        score->undoRedo(true, nullptr);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
        EXPECT_FALSE(is.pendingTuplet());

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletRatios)
{
    struct Case {
        Fraction ratio;
        bool durationAsSubdivision;
        DurationType duration;
        int dots;
        std::string expected;
        DurationType inputDuration;
    };
    const std::vector<Case> cases {
        // triplet, half: three quarters in the time of a half
        { Fraction(3, 2), false, DurationType::V_HALF, 0, "3:2[4 r4 r4] r2", DurationType::V_QUARTER },
        // quintuplet, sixteenth: five sixteenths in the time of four
        { Fraction(5, 4), true, DurationType::V_16TH, 0, "5:4[16 r16 r16 r16 r16] r4 r2", DurationType::V_16TH },
        // quintuplet, quarter: a quarter divided into five
        { Fraction(5, 4), false, DurationType::V_QUARTER, 0, "5:4[16 r16 r16 r16 r16] r4 r2", DurationType::V_16TH },
        // duplet, eighth: two eighths in the time of three
        { Fraction(2, 3), true, DurationType::V_EIGHTH, 0, "2:3[8 r8] r8 r2", DurationType::V_EIGHTH },
        // duplet, dotted quarter: a dotted quarter divided into two
        { Fraction(2, 3), false, DurationType::V_QUARTER, 1, "2:3[8 r8] r8 r2", DurationType::V_EIGHTH },
    };
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        for (const Case& c : cases) {
            MasterScore* score = pendingTupletScore(method);
            ASSERT_TRUE(score);
            InputState& is = score->inputState();

            is.setDots(c.dots);
            setPendingTuplet(score, c.ratio, c.durationAsSubdivision);
            pressDuration(score, c.duration);
            EXPECT_TRUE(score->sanityCheck());
            EXPECT_EQ(rhythm(measureAt(score, 0)), c.expected);
            EXPECT_FALSE(is.pendingTuplet());
            EXPECT_EQ(is.duration().type(), c.inputDuration);
            EXPECT_EQ(is.duration().dots(), 0);

            delete score;
        }
    }
}

TEST_F(Engraving_TupletTests, pendingTupletRest)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        setPendingTriplet(score, true);
        is.setRest(true);
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[r8 r8 r8] r4 r2");
        EXPECT_FALSE(is.pendingTuplet());
        EXPECT_EQ(is.tick(), Fraction(1, 12));

        // notes after the rest go into the tuplet
        is.setRest(false);
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[r8 8 r8] r4 r2");

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletMixedDurations)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);

        // triplet, eighth, then a quarter fills the tuplet, and the next eighth comes after it
        setPendingTriplet(score, true);
        pressDuration(score, DurationType::V_EIGHTH);
        pressDuration(score, DurationType::V_QUARTER);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 4] r4 r2");
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 4] 8 r8 r2");

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletDoesNotFit)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // a quarter on beat 4, then a quarter triplet would cross the barline
        pressDuration(score, DurationType::V_HALF);
        pressDuration(score, DurationType::V_QUARTER);
        setPendingTriplet(score, true);
        EXPECT_EQ(editErrorFromRet(pressDuration(score, DurationType::V_QUARTER)), EditError::NO_SPACE_FOR_TUPLET);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "2 4 r4");
        EXPECT_TRUE(is.pendingTupletHere());
        EXPECT_EQ(is.duration().type(), DurationType::V_QUARTER);

        // a rest neither
        is.setRest(true);
        pressDuration(score, DurationType::V_QUARTER);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "2 4 r4");
        EXPECT_TRUE(is.pendingTupletHere());
        is.setRest(false);

        // an eighth triplet fits
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "2 4 3:2[8 r8 r8]");

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletCannotDivide)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // 7:6 dividing a quarter: a quarter can't be divided into six, so nothing is entered and it keeps waiting
        setPendingTuplet(score, Fraction(7, 6), false);
        PendingTuplet pending = *is.pendingTuplet();
        pending.autoBaseLen = false;
        is.setPendingTuplet(pending);
        EXPECT_EQ(editErrorFromRet(pressDuration(score, DurationType::V_QUARTER)), EditError::TUPLET_RATIO_NOT_POSSIBLE);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
        EXPECT_TRUE(is.pendingTupletHere());

        // the same for a click
        EXPECT_EQ(editErrorFromRet(clickNote(score, Fraction(0, 1), 1)), EditError::TUPLET_RATIO_NOT_POSSIBLE);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
        EXPECT_TRUE(is.pendingTupletHere());

        // a dotted quarter can: seven sixteenths in the time of six
        is.setDots(1);
        pressDuration(score, DurationType::V_QUARTER);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "7:6[16 r16 r16 r16 r16 r16 r16] r8 r2");

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletPitchAlreadyInChord)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // a triplet waiting on the second of three eighths, whose pitch is the input pitch: the eighth is the
        // triplet's first note, and it's selected, so that the status bar describes it
        for (int i = 0; i < 3; ++i) {
            pressDuration(score, DurationType::V_EIGHTH);
        }
        is.setSegment(score->tick2segment(Fraction(1, 8), false, SegmentType::ChordRest));
        setPendingTriplet(score, true);
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "8 3:2[8 r8 r8] r8 r2");
        const ChordRest* first = chordRestAt(measureAt(score, 0), 1);
        ASSERT_TRUE(first && first->isChord() && first->tuplet());
        const EngravingItem* selected = score->selection().element();
        ASSERT_TRUE(selected && selected->isNote());
        EXPECT_EQ(toNote(selected)->chord(), first);
        EXPECT_EQ(is.tick(), Fraction(5, 24));
        // Alt+letter and T act on the triplet's first chord
        EXPECT_EQ(is.lastSegment(), first->segment());

        // a click with the pitch that's already there goes the same way
        is.setDuration(DurationType::V_EIGHTH);
        clickNote(score, Fraction(1, 1), 1);
        is.setSegment(score->tick2segment(Fraction(1, 1), false, SegmentType::ChordRest));
        setPendingTriplet(score, true);
        clickNote(score, Fraction(1, 1), 1);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 1)), "3:2[8 r8 r8] r4 r2");
        const ChordRest* clicked = chordRestAt(measureAt(score, 1), 0);
        ASSERT_TRUE(clicked && clicked->isChord() && clicked->tuplet());
        EXPECT_EQ(score->selection().element(), toChord(clicked)->upNote());

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletMovedAway)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // moving the input position cancels the tuplet: the duration enters a plain note
        setPendingTriplet(score, true);
        is.setSegment(score->tick2segment(Fraction(1, 1), false, SegmentType::ChordRest));
        EXPECT_FALSE(is.pendingTupletHere());
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_EQ(rhythm(measureAt(score, 1)), "8 r8 r4 r2");
        EXPECT_FALSE(is.pendingTuplet());

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletFollowsDottedPreviousNote)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // dotting the previous note moves the input position: the tuplet waits there instead
        pressDuration(score, DurationType::V_QUARTER);
        pressDuration(score, DurationType::V_QUARTER);
        setPendingTriplet(score, true);
        const EngravingItem* secondNote = toChord(chordRestAt(measureAt(score, 0), 1))->upNote();
        ASSERT_EQ(score->selection().element(), secondNote);
        score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
            NoteInput::toggleDots(tx, score, 1, true /*toggleForSelectionOnly*/);
        });
        EXPECT_EQ(rhythm(measureAt(score, 0)), "4 4. r8 r4");
        EXPECT_EQ(is.tick(), Fraction(5, 8));
        EXPECT_TRUE(is.pendingTupletHere());

        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "4 4. 3:2[8 r8 r8] r8");

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletBeyondScore)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // past the last measure, the tuplet goes in a new measure
        const size_t measures = score->nmeasures();
        is.setSegment(score->lastMeasure()->first(SegmentType::ChordRest));
        is.setBeyondScore(true);
        setPendingTriplet(score, true);
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        ASSERT_EQ(score->nmeasures(), measures + 1);
        EXPECT_EQ(rhythm(score->lastMeasure()), "3:2[8 r8 r8] r4 r2");

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletBeyondShortLastMeasure)
{
    MasterScore* score = pendingTupletScore();
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // a last measure of 1/4 in 4/4: the new measure is a whole 4/4 measure
    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving tuplet tests"), [&](Transaction&) {
        score->lastMeasure()->adjustToLen(Fraction(1, 4));
    });
    ASSERT_EQ(score->lastMeasure()->ticks(), Fraction(1, 4));

    // a quarter-note triplet doesn't fit in the last measure, but fits in the new one
    const size_t measures = score->nmeasures();
    is.setSegment(score->lastMeasure()->first(SegmentType::ChordRest));
    is.setBeyondScore(true);
    setPendingTriplet(score, true);
    pressDuration(score, DurationType::V_QUARTER);
    EXPECT_TRUE(score->sanityCheck());
    ASSERT_EQ(score->nmeasures(), measures + 1);
    EXPECT_EQ(rhythm(score->lastMeasure()), "3:2[4 r4 r4] r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletBeyondLocalTimeSig)
{
    MasterScore* score = pendingTupletScore();
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // a local 3/4 in the last measure: the new measure is 3/4 on this staff too
    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving tuplet tests"), [&](Transaction& tx) {
        TimeSig* ts = Factory::createTimeSig(score->dummy());
        ts->setSig(Fraction(3, 4));
        EditTimeSig::addTimeSig(tx, score, score->lastMeasure(), 0, ts, true);
    });

    // a half-note triplet doesn't fit in 3/4: refused, no measure added, and the tuplet still waits
    const size_t measures = score->nmeasures();
    is.setSegment(score->lastMeasure()->first(SegmentType::ChordRest));
    is.setBeyondScore(true);
    setPendingTriplet(score, true);
    EXPECT_EQ(editErrorFromRet(pressDuration(score, DurationType::V_HALF)), EditError::NO_SPACE_FOR_TUPLET);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(score->nmeasures(), measures);
    EXPECT_TRUE(is.pendingTupletHere());

    // a quarter-note triplet fits
    pressDuration(score, DurationType::V_QUARTER);
    EXPECT_TRUE(score->sanityCheck());
    ASSERT_EQ(score->nmeasures(), measures + 1);
    EXPECT_EQ(rhythm(score->lastMeasure()), "3:2[4 r4 r4] r4");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNested)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // a quarter triplet on beats 1 and 2
        setPendingTriplet(score, true);
        for (int i = 0; i < 3; ++i) {
            pressDuration(score, DurationType::V_QUARTER);
        }
        ASSERT_EQ(rhythm(measureAt(score, 0)), "3:2[4 4 4] r2");

        // on its last quarter, another quarter triplet doesn't fit: nothing is entered, it keeps waiting
        is.setSegment(score->tick2segment(Fraction(1, 3), false, SegmentType::ChordRest));
        setPendingTriplet(score, true);
        EXPECT_EQ(editErrorFromRet(pressDuration(score, DurationType::V_QUARTER)), EditError::NO_SPACE_FOR_TUPLET);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[4 4 4] r2");
        EXPECT_TRUE(is.pendingTupletHere());

        // on its second quarter, an eighth triplet replaces it
        is.setSegment(score->tick2segment(Fraction(1, 6), false, SegmentType::ChordRest));
        setPendingTriplet(score, true);
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[4 3:2[8 r8 r8] 4] r2");
        EXPECT_EQ(is.tick(), Fraction(2, 9));

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletOtherVoiceSelected)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // the tuplet and its first note go in the input voice
        enterVoice2Quarters(score);
        setPendingTriplet(score, true);
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 r8 r8] r4 r2");
        EXPECT_EQ(is.track(), 0);
        EXPECT_EQ(is.tick(), Fraction(1, 12));

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletInsideLongerChordRest)
{
    // the tuplet waits on beat 2, inside a half note or rest: it shortens it, as a plain note does
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        for (bool rest : { false, true }) {
            for (DurationType duration : { DurationType::V_EIGHTH, DurationType::V_QUARTER }) {
                MasterScore* score = pendingTupletScore(method);
                ASSERT_TRUE(score);
                InputState& is = score->inputState();

                is.setRest(rest);
                pressDuration(score, DurationType::V_HALF);
                is.setRest(false);
                enterVoice2Quarters(score);
                is.setSegment(score->tick2segment(Fraction(1, 4), false, SegmentType::ChordRest));
                ASSERT_FALSE(is.cr());

                setPendingTriplet(score, true);
                pressDuration(score, duration);
                EXPECT_TRUE(score->sanityCheck());
                const std::string first = rest ? "r4" : "4";
                if (duration == DurationType::V_EIGHTH) {
                    EXPECT_EQ(rhythm(measureAt(score, 0)), first + " 3:2[8 r8 r8] r2");
                    EXPECT_EQ(is.tick(), Fraction(1, 3));
                } else {
                    EXPECT_EQ(rhythm(measureAt(score, 0)), first + " 3:2[4 r4 r4] r4");
                    EXPECT_EQ(is.tick(), Fraction(5, 12));
                }
                EXPECT_FALSE(is.pendingTuplet());
                EXPECT_EQ(is.track(), 0);

                delete score;
            }
        }
    }
}

TEST_F(Engraving_TupletTests, pendingTupletInsideLongerChordRestInTuplet)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // a quarter triplet on beats 1 and 2
        setPendingTriplet(score, true);
        for (int i = 0; i < 3; ++i) {
            pressDuration(score, DurationType::V_QUARTER);
        }
        enterVoice2Quarters(score);
        ASSERT_EQ(rhythm(measureAt(score, 0)), "3:2[4 4 4] r2");

        // the tuplet waits on beat 2, inside the second quarter: it fits up to the end of the quarter triplet
        is.setSegment(score->tick2segment(Fraction(1, 4), false, SegmentType::ChordRest));
        ASSERT_FALSE(is.cr());
        setPendingTriplet(score, true);
        EXPECT_EQ(editErrorFromRet(pressDuration(score, DurationType::V_QUARTER)), EditError::NO_SPACE_FOR_TUPLET);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[4 4 4] r2");
        EXPECT_TRUE(is.pendingTupletHere());
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[4 8 3:2[8 r8 r8] 8] r2");
        EXPECT_FALSE(is.pendingTuplet());

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletDrums)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "tupletDrums.mscx");
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_QUARTER);
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);

    // a snare (voice 1) takes the tuplet
    is.setNotes({ NoteVal(38) });
    setPendingTriplet(score, true);
    pressDuration(score, DurationType::V_EIGHTH);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 r8 r8] r4 r2");

    // a bass drum (voice 2) takes it to its own voice: no empty tuplet in voice 1
    auto crAt = [score](const Fraction& tick, track_idx_t track) -> const ChordRest* {
        const Segment* s = score->tick2segment(tick, false, SegmentType::ChordRest);
        return s ? toChordRest(s->element(track)) : nullptr;
    };
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(1, 2), false, SegmentType::ChordRest));
    is.setNotes({ NoteVal(36) });
    setPendingTriplet(score, true);
    pressDuration(score, DurationType::V_EIGHTH);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_FALSE(is.pendingTuplet());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 r8 r8] r4 r2");
    const ChordRest* bassDrum = crAt(Fraction(1, 2), 1);
    ASSERT_TRUE(bassDrum && bassDrum->isChord() && bassDrum->tuplet());
    EXPECT_EQ(bassDrum->tuplet()->ratio(), Fraction(3, 2));
    EXPECT_EQ(toChord(bassDrum)->upNote()->pitch(), 36);
    EXPECT_EQ(is.track(), 1);
    EXPECT_EQ(is.tick(), Fraction(7, 12));

    // where the tuplet doesn't fit, a snare is refused, and so is a bass drum in its own voice: it keeps waiting there
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(1, 2), false, SegmentType::ChordRest));
    setPendingTriplet(score, true);
    is.setNotes({ NoteVal(38) });
    EXPECT_EQ(editErrorFromRet(pressDuration(score, DurationType::V_HALF)), EditError::NO_SPACE_FOR_TUPLET);
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 r8 r8] r4 r2");
    EXPECT_TRUE(is.pendingTupletHere());
    is.setNotes({ NoteVal(36) });
    EXPECT_EQ(editErrorFromRet(pressDuration(score, DurationType::V_HALF)), EditError::NO_SPACE_FOR_TUPLET);
    EXPECT_TRUE(is.pendingTupletHere());
    EXPECT_EQ(is.track(), 1);

    // and back: a snare takes it to voice 1
    is.setNotes({ NoteVal(38) });
    pressDuration(score, DurationType::V_EIGHTH);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_FALSE(is.pendingTuplet());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 r8 r8] r4 3:2[8 r8 r8] r4");
    EXPECT_EQ(is.track(), 0);

    // picking a drum while the tuplet waits, as in By duration input: the tuplet goes with it, at the same tick
    is.setSegment(score->tick2segment(Fraction(1, 1), false, SegmentType::ChordRest));
    setPendingTriplet(score, true);
    is.moveToDrumVoice(1);
    EXPECT_TRUE(is.pendingTupletHere());
    EXPECT_EQ(is.track(), 1);
    EXPECT_EQ(is.tick(), Fraction(1, 1));
    is.moveToDrumVoice(0);
    EXPECT_TRUE(is.pendingTupletHere());
    EXPECT_EQ(is.track(), 0);

    // the voice a tuplet command starts the wait in: the next drum's, if it's another voice
    is.setNotes({ NoteVal(36) });
    EXPECT_EQ(is.otherDrumVoice(), std::optional<voice_idx_t>(1));
    is.setNotes({ NoteVal(38) });
    EXPECT_FALSE(is.otherDrumVoice());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletDrumPad)
{
    // in Rhythm input, a drum pad key enters a drum: a bass drum takes the tuplet to voice 2
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "tupletDrums.mscx");
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_QUARTER);
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::RHYTHM);

    setPendingTriplet(score, true);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
        NoteInput::addPitch(tx, score, NoteInputParams { 0, 36 }, false, false);
    });
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_FALSE(is.pendingTuplet());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
    const Segment* s = score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest);
    ASSERT_TRUE(s && s->element(1) && s->element(1)->isChord());
    const Chord* bassDrum = toChord(s->element(1));
    ASSERT_TRUE(bassDrum->tuplet());
    EXPECT_EQ(bassDrum->tuplet()->ratio(), Fraction(3, 2));
    EXPECT_EQ(bassDrum->actualTicks(), Fraction(1, 6));
    EXPECT_EQ(bassDrum->upNote()->pitch(), 36);
    EXPECT_EQ(is.track(), 1);
    EXPECT_EQ(is.tick(), Fraction(1, 6));

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletRhythmSelectedDrum)
{
    // in Rhythm input, the selected note's drum is entered, in its own voice; the tuplet goes with it there
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "tupletDrums.mscx");
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setDuration(DurationType::V_QUARTER);
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::RHYTHM);

    auto crAt = [score](const Fraction& tick, track_idx_t track) -> const ChordRest* {
        const Segment* s = score->tick2segment(tick, false, SegmentType::ChordRest);
        return s ? toChordRest(s->element(track)) : nullptr;
    };

    // a bass drum (voice 2) entered at `tick`, then changed to a snare (voice 1) and selected; the bass drum is still the input note
    auto selectSnareInVoice2 = [&](const Fraction& tick) {
        is.setTrack(1);
        is.setSegment(score->tick2segment(tick, false, SegmentType::ChordRest));
        is.setDuration(DurationType::V_QUARTER);
        is.setNotes({ NoteVal(36) });
        score->deselectAll();
        pressDuration(score, DurationType::V_QUARTER);
        const ChordRest* cr = crAt(tick, 1);
        ASSERT_TRUE(cr && cr->isChord());
        Note* note = toChord(cr)->upNote();
        score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction&) {
            note->undoChangeProperty(Pid::PITCH, 38);
        });
        score->select(note, SelectType::SINGLE, 0);
        is.setTrack(1);
        is.setSegment(score->tick2segment(tick, false, SegmentType::ChordRest));
        ASSERT_EQ(is.notes().front().pitch, 36);
    };

    // with no tuplet waiting, the snare goes into voice 1
    ASSERT_NO_FATAL_FAILURE(selectSnareInVoice2(Fraction(0, 1)));
    pressDuration(score, DurationType::V_EIGHTH);
    EXPECT_TRUE(score->sanityCheck());
    const ChordRest* control = crAt(Fraction(0, 1), 0);
    ASSERT_TRUE(control && control->isChord());
    EXPECT_EQ(toChord(control)->upNote()->pitch(), 38);

    // a tuplet command waits in the snare's voice, as it takes the selected note as the next one
    ASSERT_NO_FATAL_FAILURE(selectSnareInVoice2(Fraction(1, 1)));
    NoteInput::useSelectedNoteForRhythm(score);
    EXPECT_EQ(is.otherDrumVoice(), std::optional<voice_idx_t>(0));

    // with a tuplet waiting, the snare takes it to voice 1 too, also from another voice with the bass drum as the input note
    is.setNotes({ NoteVal(36) });
    setPendingTriplet(score, true);
    pressDuration(score, DurationType::V_EIGHTH);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_FALSE(is.pendingTuplet());
    const ChordRest* snare = crAt(Fraction(1, 1), 0);
    ASSERT_TRUE(snare && snare->isChord());
    EXPECT_EQ(toChord(snare)->upNote()->pitch(), 38);
    ASSERT_TRUE(snare->tuplet());
    EXPECT_EQ(snare->tuplet()->ratio(), Fraction(3, 2));
    const ChordRest* voice2 = crAt(Fraction(1, 1), 1);
    EXPECT_TRUE(voice2 && !voice2->tuplet());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletDrumVoiceInsideTuplet)
{
    // the drum's voice has a tuplet around the input position: the waiting tuplet goes to that tuplet's start,
    // as a voice change does, whether the drum is picked first or comes with the duration
    for (bool pickDrumFirst : { true, false }) {
        SCOPED_TRACE(pickDrumFirst ? "drum picked first" : "drum with the duration");
        MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "tupletDrums.mscx");
        ASSERT_TRUE(score);
        InputState& is = score->inputState();
        is.setTrack(0);
        is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
        is.setNoteEntryMode(true);
        is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
        auto crAt = [score](const Fraction& tick, track_idx_t track) -> const ChordRest* {
            const Segment* s = score->tick2segment(tick, false, SegmentType::ChordRest);
            return s ? toChordRest(s->element(track)) : nullptr;
        };

        // a quarter triplet of bass drums in voice 2, then a snare eighth in voice 1
        is.setNotes({ NoteVal(36) });
        setPendingTriplet(score, true);
        for (int i = 0; i < 3; ++i) {
            pressDuration(score, DurationType::V_QUARTER);
        }
        is.setTrack(0);
        is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
        is.setNotes({ NoteVal(38) });
        pressDuration(score, DurationType::V_EIGHTH);
        ASSERT_EQ(is.tick(), Fraction(1, 8));

        // a triplet waits at beat 1.5 in voice 1; a bass drum takes it to the voice 2 triplet's start
        setPendingTriplet(score, true);
        is.setNotes({ NoteVal(36) });
        if (pickDrumFirst) {
            is.moveToDrumVoice(1);
            EXPECT_TRUE(is.pendingTupletHere());
            EXPECT_EQ(is.track(), 1);
            EXPECT_EQ(is.tick(), Fraction(0, 1));
        }
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_FALSE(is.pendingTuplet());

        // nested in the first note; the other two notes stay as they were
        const ChordRest* first = crAt(Fraction(0, 1), 1);
        ASSERT_TRUE(first && first->isChord() && first->tuplet());
        EXPECT_EQ(first->tuplet()->ratio(), Fraction(3, 2));
        EXPECT_TRUE(first->tuplet()->tuplet());
        for (const Fraction& tick : { Fraction(1, 6), Fraction(1, 3) }) {
            const ChordRest* cr = crAt(tick, 1);
            ASSERT_TRUE(cr && cr->isChord() && cr->tuplet());
            EXPECT_EQ(cr->durationType(), TDuration(DurationType::V_QUARTER));
            EXPECT_FALSE(cr->tuplet()->tuplet());
        }

        delete score;
    }
}
