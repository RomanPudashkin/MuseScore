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
//    pending tuplets taken up by a note entered with its pitch
//     a click, a TAB fret or a drum pad at the input position
//     where the tuplet waits: the input duration sizes it
//-----------------------------------------

TEST_F(Engraving_TupletTests, pendingTupletTakenUpByNote)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // a click where the tuplet waits: a quarter triplet, with the clicked E5 first
        setPendingTriplet(score, true);
        clickNote(score, Fraction(0, 1), 1);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[4 r4 r4] r2");
        EXPECT_EQ(toChord(chordRestAt(measureAt(score, 0), 0))->upNote()->pitch(), 76);
        EXPECT_FALSE(is.pendingTuplet());
        EXPECT_EQ(is.tick(), Fraction(1, 6));

        // a click elsewhere enters a plain note: the tuplet no longer waits at the input position
        is.setSegment(score->tick2segment(Fraction(1, 2), false, SegmentType::ChordRest));
        setPendingTriplet(score, true);
        clickNote(score, Fraction(1, 1), 1);
        EXPECT_EQ(rhythm(measureAt(score, 1)), "4 r4 r2");
        EXPECT_FALSE(is.pendingTupletHere());

        // where it doesn't fit, nothing is entered and it keeps waiting
        is.setSegment(score->tick2segment(Fraction(3, 2), false, SegmentType::ChordRest));
        setPendingTriplet(score, true);
        is.setDuration(DurationType::V_HALF);
        EXPECT_EQ(editErrorFromRet(clickNote(score, Fraction(3, 2), 1)), EditError::NO_SPACE_FOR_TUPLET);
        EXPECT_EQ(rhythm(measureAt(score, 1)), "4 r4 r2");
        EXPECT_TRUE(is.pendingTupletHere());

        // a note name key in Rhythm input goes the same way
        is.setDuration(DurationType::V_EIGHTH);
        score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
            NoteInput::addPitch(tx, score, NoteInputParams { 35 }, false, false);
        });
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 1)), "4 r4 3:2[8 r8 r8] r4");
        EXPECT_FALSE(is.pendingTuplet());

        // an inserted note doesn't take it up: the inserted time is the input duration
        is.setSegment(score->tick2segment(Fraction(5, 4), false, SegmentType::ChordRest));
        setPendingTriplet(score, true);
        score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
            NoteInput::addPitch(tx, score, NoteInputParams { 35 }, false, true);
        });
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 1)), "4 8 r4 3:2[8 r8 r8] r4");
        EXPECT_FALSE(is.pendingTupletHere());

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletTakenUpByNoteBeyondScore)
{
    MasterScore* score = pendingTupletScore(NoteEntryMethod::RHYTHM);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    const size_t measures = score->nmeasures();
    is.setSegment(score->lastMeasure()->first(SegmentType::ChordRest));
    is.setBeyondScore(true);

    // a whole note triplet doesn't fit in a 4/4 measure: no measure is added
    setPendingTriplet(score, true);
    is.setDuration(DurationType::V_WHOLE);
    EXPECT_EQ(editErrorFromRet(clickNote(score, is.tick(), 1, true)), EditError::NO_SPACE_FOR_TUPLET);
    EXPECT_EQ(score->nmeasures(), measures);
    EXPECT_TRUE(is.pendingTupletHere());

    // an eighth triplet goes in one new measure
    is.setDuration(DurationType::V_EIGHTH);
    clickNote(score, is.tick(), 1, true);
    EXPECT_TRUE(score->sanityCheck());
    ASSERT_EQ(score->nmeasures(), measures + 1);
    EXPECT_EQ(rhythm(score->lastMeasure()), "3:2[8 r8 r8] r4 r2");
    EXPECT_FALSE(is.pendingTuplet());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletRepeat)
{
    // [GIVEN] A quarter chord C E, and an eighth triplet waiting on beat 2
    MasterScore* score = tripletAfterQuarterScore(NoteEntryMethod::BY_DURATION, DurationType::V_EIGHTH,
                                                  { NoteVal(60), NoteVal(64) });
    ASSERT_TRUE(score);

    // [WHEN] R repeats the chord
    repeatChord(score, toChord(chordRestAt(measureAt(score, 0), 0)));

    // [THEN] The chord takes up the triplet, sized by the input duration
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "4 3:2[8 r8 r8] r2");
    const ChordRest* repeated = chordRestAt(measureAt(score, 0), 1);
    ASSERT_TRUE(repeated);
    ASSERT_TRUE(repeated->isChord());
    EXPECT_EQ(toChord(repeated)->notes().size(), 2u);
    EXPECT_FALSE(score->inputState().pendingTuplet());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletMidi)
{
    // [GIVEN] In Rhythm input, a quarter C, and an eighth triplet waiting on beat 2
    MasterScore* score = tripletAfterQuarterScore(NoteEntryMethod::RHYTHM, DurationType::V_EIGHTH);
    ASSERT_TRUE(score);

    // [WHEN] A MIDI note is played
    const muse::Ret ret = playMidiNote(score, 62);

    // [THEN] It takes up the triplet
    EXPECT_TRUE(ret);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "4 3:2[8 r8 r8] r2");
    EXPECT_FALSE(score->inputState().pendingTuplet());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletMidiDoesNotFit)
{
    // [GIVEN] In Rhythm input, a quarter C, and a half triplet waiting on beat 2, which doesn't fit in the measure
    MasterScore* score = tripletAfterQuarterScore(NoteEntryMethod::RHYTHM, DurationType::V_HALF);
    ASSERT_TRUE(score);

    // [WHEN] A MIDI note is played
    const muse::Ret ret = playMidiNote(score, 62);

    // [THEN] It is refused, and the triplet keeps waiting
    EXPECT_EQ(editErrorFromRet(ret), EditError::NO_SPACE_FOR_TUPLET);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "4 r4 r2");
    EXPECT_TRUE(score->inputState().pendingTupletHere());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletMidiUnmappedDrum)
{
    // [GIVEN] A drum set in Rhythm input, and an eighth triplet waiting at the start
    MasterScore* score = drumTripletScore();
    ASSERT_TRUE(score);

    // [WHEN] A MIDI note is played for a drum that the drum set doesn't map
    playMidiNote(score, unmappedDrumPitch(score));

    // [THEN] Nothing is entered, and the triplet keeps waiting
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
    EXPECT_TRUE(score->inputState().pendingTupletHere());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletMidiDrumVoice)
{
    // [GIVEN] A drum set in Rhythm input, and an eighth triplet waiting at the start of voice 1
    MasterScore* score = drumTripletScore();
    ASSERT_TRUE(score);

    // [WHEN] A MIDI note is played for the bass drum, which the drum set puts in voice 2
    playMidiNote(score, 36);

    // [THEN] The bass drum takes up the triplet in voice 2
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_FALSE(score->inputState().pendingTuplet());
    EXPECT_EQ(rhythm(measureAt(score, 0), 1), "3:2[8 r8 r8] r4 r2");
    EXPECT_EQ(score->inputState().track(), track_idx_t(1));

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletRepeatUnmappedDrum)
{
    // [GIVEN] A drum set in Rhythm input, a snare in measure 2 that the drum set no longer maps, and an eighth
    // triplet waiting at the start of measure 1
    MasterScore* score = drumTripletScore();
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setSegment(measureAt(score, 1)->first(SegmentType::ChordRest));
    enterNote(score, 38);
    const ChordRest* snare = chordRestAt(measureAt(score, 1), 0);
    ASSERT_TRUE(snare);
    ASSERT_TRUE(snare->isChord());
    is.drumset()->drum(38).name.clear();
    is.setSegment(measureAt(score, 0)->first(SegmentType::ChordRest));
    setPendingTriplet(score, true);
    ASSERT_TRUE(is.pendingTupletHere());

    // [WHEN] R repeats the snare
    repeatChord(score, toChord(snare));

    // [THEN] Nothing is entered, and the triplet keeps waiting
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
    EXPECT_TRUE(is.pendingTupletHere());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletTie)
{
    // [GIVEN] A quarter chord C E, and an eighth triplet waiting on beat 2
    MasterScore* score = tripletAfterQuarterScore(NoteEntryMethod::BY_DURATION, DurationType::V_EIGHTH,
                                                  { NoteVal(60), NoteVal(64) });
    ASSERT_TRUE(score);

    // [WHEN] The tie key is pressed
    const muse::Ret ret = EditTie::cmdAddTie(score);

    // [THEN] A chord C E, each note tied from the chord before, takes up the triplet
    EXPECT_TRUE(ret);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "4~ 3:2[8 r8 r8] r2");
    EXPECT_FALSE(score->inputState().pendingTuplet());
    const ChordRest* first = chordRestAt(measureAt(score, 0), 0);
    const ChordRest* tied = chordRestAt(measureAt(score, 0), 1);
    ASSERT_TRUE(first);
    ASSERT_TRUE(first->isChord());
    ASSERT_EQ(toChord(first)->notes().size(), 2u);
    ASSERT_TRUE(tied);
    ASSERT_TRUE(tied->isChord());
    ASSERT_TRUE(tied->tuplet());
    ASSERT_EQ(toChord(tied)->notes().size(), 2u);
    for (size_t i = 0; i < 2; ++i) {
        const Note* note = toChord(tied)->notes()[i];
        ASSERT_TRUE(note->tieBack());
        EXPECT_EQ(note->tieBack()->startNote(), toChord(first)->notes()[i]);
    }

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletTieDoesNotFit)
{
    // [GIVEN] A quarter C, and a half triplet waiting on beat 2, which doesn't fit in the measure
    MasterScore* score = tripletAfterQuarterScore(NoteEntryMethod::BY_DURATION, DurationType::V_HALF);
    ASSERT_TRUE(score);

    // [WHEN] The tie key is pressed
    const muse::Ret ret = EditTie::cmdAddTie(score);

    // [THEN] It is refused, and the triplet keeps waiting
    EXPECT_EQ(editErrorFromRet(ret), EditError::NO_SPACE_FOR_TUPLET);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "4 r4 r2");
    EXPECT_TRUE(score->inputState().pendingTupletHere());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletTieOnNote)
{
    // [GIVEN] C D E F, the input position moved back onto E (selected), and a quarter triplet waiting there
    MasterScore* score = pendingTupletScore(NoteEntryMethod::BY_DURATION);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    for (int pitch : { 60, 62, 64, 65 }) {
        enterNote(score, pitch);
    }
    is.setSegment(score->tick2segment(Fraction(1, 2), false, SegmentType::ChordRest));
    score->select(toChord(is.cr())->upNote());
    setPendingTriplet(score, true);

    // [WHEN] The tie key is pressed
    EditTie::cmdAddTie(score);

    // [THEN] A D tied from the D before the input position takes up the triplet; E isn't tied forward
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "4 4~ 3:2[4 r4 r4]");
    EXPECT_FALSE(is.pendingTuplet());
    const ChordRest* d = chordRestAt(measureAt(score, 0), 1);
    const ChordRest* tied = chordRestAt(measureAt(score, 0), 2);
    ASSERT_TRUE(d);
    ASSERT_TRUE(d->isChord());
    ASSERT_TRUE(tied);
    ASSERT_TRUE(tied->isChord());
    ASSERT_TRUE(tied->tuplet());
    ASSERT_TRUE(toChord(tied)->upNote()->tieBack());
    EXPECT_EQ(toChord(tied)->upNote()->tieBack()->startNote(), toChord(d)->upNote());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletTieAfterGap)
{
    // [GIVEN] In voice 2, a whole-note C in measure 1 and nothing in measure 2, the input position on beat 3 of
    // measure 2, and a quarter triplet waiting there
    MasterScore* score = pendingTupletScore(NoteEntryMethod::BY_DURATION);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    Measure* m1 = measureAt(score, 0);
    Measure* m2 = measureAt(score, 1);
    ASSERT_TRUE(m1);
    ASSERT_TRUE(m2);
    is.setTrack(1);
    is.setDuration(DurationType::V_WHOLE);
    enterNote(score, 72);
    // voice 1 quarters in measure 2, for an input position on beat 3
    is.setTrack(0);
    is.setDuration(DurationType::V_QUARTER);
    is.setSegment(m2->first(SegmentType::ChordRest));
    for (int pitch : { 60, 62, 64, 65 }) {
        enterNote(score, pitch);
    }
    ASSERT_EQ(rhythm(m1, 1), "1");
    ASSERT_FALSE(m2->hasVoice(1));
    is.setTrack(1);
    is.setSegment(score->tick2segment(m2->tick() + Fraction(1, 2), false, SegmentType::ChordRest));
    setPendingTriplet(score, true);
    ASSERT_TRUE(is.pendingTupletHere());

    // [WHEN] The tie key is pressed
    const muse::Ret ret = EditTie::cmdAddTie(score);

    // [THEN] Nothing changes: C doesn't end where the triplet waits, so there is nothing to tie from
    EXPECT_TRUE(ret);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(m1, 1), "1");
    EXPECT_FALSE(m2->hasVoice(1));
    EXPECT_TRUE(is.pendingTupletHere());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletTieBeyondScore)
{
    // [GIVEN] A full last measure C D E F, the input position past the end of the score, and an eighth triplet waiting
    // there
    MasterScore* score = tripletBeyondScoreScore(DurationType::V_EIGHTH);
    ASSERT_TRUE(score);
    ASSERT_TRUE(score->inputState().beyondScore());
    const size_t measures = score->nmeasures();

    // [WHEN] The tie key is pressed
    const muse::Ret ret = EditTie::cmdAddTie(score);

    // [THEN] One measure is appended, which the triplet starts with an F tied into it
    EXPECT_TRUE(ret);
    EXPECT_TRUE(score->sanityCheck());
    ASSERT_EQ(score->nmeasures(), measures + 1);
    EXPECT_EQ(rhythm(measureAt(score, static_cast <int>(measures) - 1)), "4 4 4 4~");
    EXPECT_EQ(rhythm(score->lastMeasure()), "3:2[8 r8 r8] r4 r2");
    EXPECT_FALSE(score->inputState().pendingTuplet());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletTieBeyondScoreDoesNotFit)
{
    // [GIVEN] A full last measure C D E F, the input position past the end of the score, and a whole-note triplet
    // waiting there, which is longer than a measure
    MasterScore* score = tripletBeyondScoreScore(DurationType::V_WHOLE);
    ASSERT_TRUE(score);
    ASSERT_TRUE(score->inputState().beyondScore());
    const size_t measures = score->nmeasures();

    // [WHEN] The tie key is pressed
    const muse::Ret ret = EditTie::cmdAddTie(score);

    // [THEN] It is refused: no measure is appended, F isn't tied, and the triplet keeps waiting
    EXPECT_EQ(editErrorFromRet(ret), EditError::NO_SPACE_FOR_TUPLET);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(score->nmeasures(), measures);
    EXPECT_EQ(rhythm(score->lastMeasure()), "4 4 4 4");
    EXPECT_TRUE(score->inputState().pendingTupletHere());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletTakenUpByInsertBeyondScore)
{
    // [GIVEN] A full last measure C D E F, the input position past the end of the score, and a quarter triplet waiting
    // there
    MasterScore* score = tripletBeyondScoreScore(DurationType::V_QUARTER);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    ASSERT_TRUE(is.beyondScore());
    Measure* last = score->lastMeasure();
    const size_t measures = score->nmeasures();

    // [WHEN] A note is inserted (Ctrl+Shift+letter)
    const muse::Ret ret = score->transactionManager()->transaction(
        TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        NoteInput::addPitch(tx, score, NoteInputParams { 0 }, false, true);
    });

    // [THEN] The triplet takes up the note in a new measure, and the last measure stays as it was
    EXPECT_TRUE(ret);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(last), "4 4 4 4");
    ASSERT_EQ(score->nmeasures(), measures + 1);
    EXPECT_EQ(score->lastMeasure()->ticks(), Fraction(4, 4));
    EXPECT_EQ(rhythm(score->lastMeasure()), "3:2[4 r4 r4] r2");
    EXPECT_FALSE(is.beyondScore());
    EXPECT_FALSE(is.pendingTuplet());

    delete score;
}

TEST_F(Engraving_TupletTests, insertBeyondScoreAfterTupletAddsMeasure)
{
    // [GIVEN] A last measure that ends with an eighth triplet, and the input position past the end of the score
    MasterScore* score = pendingTupletScore();
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    Measure* last = score->lastMeasure();
    is.setSegment(last->first(SegmentType::ChordRest));
    for (int pitch : { 60, 62, 64, 65 }) {
        enterNote(score, pitch);
    }
    ChordRest* fourth = toChordRest(last->findSegment(SegmentType::ChordRest, last->tick() + Fraction(3, 4))->element(0));
    ASSERT_TRUE(fourth);
    ASSERT_TRUE(addTuplet(fourth, Fraction(3, 2), TDuration(DurationType::V_EIGHTH)));
    ASSERT_EQ(rhythm(last), "4 4 4 3:2[8 r8 r8]");
    is.setSegment(last->last(SegmentType::ChordRest));
    is.setBeyondScore(true);
    const size_t measures = score->nmeasures();

    // [WHEN] A note is entered in Insert input
    is.setNoteEntryMethod(NoteEntryMethod::TIMEWISE);
    const muse::Ret ret = score->transactionManager()->transaction(
        TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        NoteInput::addPitch(tx, score, NoteInputParams { 0 }, false, false);
    });

    // [THEN] It goes in a new measure, and the triplet stays as it was
    EXPECT_TRUE(ret);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(last), "4 4 4 3:2[8 r8 r8]");
    ASSERT_EQ(score->nmeasures(), measures + 1);
    EXPECT_EQ(score->lastMeasure()->ticks(), Fraction(4, 4));
    EXPECT_EQ(rhythm(score->lastMeasure()), "4 r4 r2");
    EXPECT_FALSE(is.beyondScore());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletMeasureRepeat)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // 1-measure repeats in measures 2 and 3
        Measure* m2 = measureAt(score, 1);
        Measure* m3 = measureAt(score, 2);
        score->transactionManager()->transaction(TranslatableString::untranslatable("Pending tuplet tests"), [&](Transaction& tx) {
            EditMeasureRepeat::addMeasureRepeat(tx, score, m2, 1, 0);
            EditMeasureRepeat::addMeasureRepeat(tx, score, m3, 1, 0);
        });
        ASSERT_TRUE(m2->isMeasureRepeatGroup(0));
        ASSERT_TRUE(m3->isMeasureRepeatGroup(0));

        // a triplet that fills the measure removes the repeat first, as a plain note does
        is.setSegment(m2->first(SegmentType::ChordRest));
        setPendingTriplet(score, true);
        pressDuration(score, DurationType::V_HALF);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_FALSE(m2->isMeasureRepeatGroup(0));
        EXPECT_EQ(rhythm(m2), "3:2[2 r2 r2]");

        // undo brings back the repeat and the waiting tuplet
        score->undoRedo(true, nullptr);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_TRUE(m2->isMeasureRepeatGroup(0));
        EXPECT_TRUE(is.pendingTupletHere());

        // a shorter one too
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_FALSE(m2->isMeasureRepeatGroup(0));
        EXPECT_EQ(rhythm(m2), "3:2[8 r8 r8] r4 r2");

        // one that doesn't fit the measure leaves the repeat and keeps waiting
        is.setSegment(m3->first(SegmentType::ChordRest));
        setPendingTriplet(score, true);
        EXPECT_EQ(editErrorFromRet(pressDuration(score, DurationType::V_WHOLE)), EditError::NO_SPACE_FOR_TUPLET);
        EXPECT_TRUE(m3->isMeasureRepeatGroup(0));
        EXPECT_TRUE(is.pendingTupletHere());

        // a click takes it up the same way
        is.setDuration(DurationType::V_EIGHTH);
        clickNote(score, m3->tick(), 1);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_FALSE(m3->isMeasureRepeatGroup(0));
        EXPECT_EQ(rhythm(m3), "3:2[8 r8 r8] r4 r2");

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletTab)
{
    MasterScore* score = pendingTupletTabScore();
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setString(2);

    // the first digit makes a quarter triplet; the input position stays on it, for a second digit
    setPendingTriplet(score, true);
    addFret(score, 1);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[4 r4 r4] r2");
    EXPECT_FALSE(is.pendingTuplet());
    EXPECT_EQ(is.tick(), Fraction(0, 1));
    const Chord* chord = toChord(chordRestAt(measureAt(score, 0), 0));
    ASSERT_EQ(chord->notes().size(), 1u);
    EXPECT_EQ(chord->upNote()->fret(), 1);

    // a second digit makes fret 12, another string joins the chord
    addFret(score, 2);
    EXPECT_EQ(chord->upNote()->fret(), 12);
    is.setString(4);
    addFret(score, 3);
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[4 r4 r4] r2");
    EXPECT_EQ(chord->notes().size(), 2u);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletTabSameString)
{
    // a fret on the string of the note where the tuplet waits changes that note, as with no tuplet waiting
    for (int string = 0; string < 6; ++string) {
        SCOPED_TRACE("string " + std::to_string(string));
        MasterScore* score = pendingTupletTabScore();
        ASSERT_TRUE(score);
        InputState& is = score->inputState();
        is.setString(string);

        addFret(score, 3);
        setPendingTriplet(score, true);
        addFret(score, 2);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[4 r4 r4] r2");
        const Chord* chord = toChord(chordRestAt(measureAt(score, 0), 0));
        ASSERT_EQ(chord->notes().size(), 1u);
        EXPECT_EQ(chord->upNote()->fret(), 2);
        EXPECT_EQ(chord->upNote()->string(), string);
        // selected, so that the status bar describes it
        EXPECT_EQ(score->selection().element(), chord->upNote());

        delete score;
    }
}

//-----------------------------------------
//    pending tuplets with dotted durations
//     single and double dots, before and after the
//     tuplet command
//-----------------------------------------

TEST_F(Engraving_TupletTests, pendingTupletDots)
{
    // a dotted input duration stays dotted, as without a tuplet: a dotted eighth triplet, of notes or rests
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        for (int dots : { 1, 2 }) {
            for (bool rest : { false, true }) {
                MasterScore* score = pendingTupletScore(method);
                ASSERT_TRUE(score);
                InputState& is = score->inputState();

                is.setDots(dots);
                is.setRest(rest);
                setPendingTriplet(score, true);
                pressDuration(score, DurationType::V_EIGHTH);
                EXPECT_TRUE(score->sanityCheck());
                const std::string first = rest ? "r8" : "8";
                EXPECT_EQ(rhythm(measureAt(score, 0)),
                          dots == 1 ? "3:2[" + first + ". r8. r8.] r8 r2" : "3:2[" + first + ".. r8.. r8..] r16 r2");
                EXPECT_FALSE(is.pendingTuplet());
                EXPECT_EQ(is.duration().dots(), dots);

                delete score;
            }
        }
    }
}

TEST_F(Engraving_TupletTests, pendingTupletDotWhileWaiting)
{
    // a dot pressed while the tuplet waits: the same as before the tuplet command;
    // pressed again it goes, and the other dot replaces it
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        for (int dots : { 1, 2 }) {
            MasterScore* score = pendingTupletScore(method);
            ASSERT_TRUE(score);
            InputState& is = score->inputState();

            setPendingTriplet(score, true);
            pressDot(score, dots);
            EXPECT_TRUE(is.pendingTupletHere());
            EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
            EXPECT_EQ(is.duration().dots(), dots);
            pressDot(score, dots);
            EXPECT_EQ(is.duration().dots(), 0);
            pressDot(score, 3 - dots);
            pressDot(score, dots);
            EXPECT_TRUE(is.pendingTupletHere());
            EXPECT_EQ(is.duration().dots(), dots);

            pressDuration(score, DurationType::V_EIGHTH);
            EXPECT_TRUE(score->sanityCheck());
            EXPECT_EQ(rhythm(measureAt(score, 0)), dots == 1 ? "3:2[8. r8. r8.] r8 r2" : "3:2[8.. r8.. r8..] r16 r2");

            delete score;
        }
    }
}

TEST_F(Engraving_TupletTests, pendingTupletDottedDivide)
{
    // a dotted length is divided like a selected dotted note: plain notes where they fit
    // triplet, dotted half: three quarters (3:3); triplet, double-dotted half: three eighths in the time of 7
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        for (int dots : { 1, 2 }) {
            MasterScore* score = pendingTupletScore(method);
            ASSERT_TRUE(score);
            InputState& is = score->inputState();

            is.setDots(dots);
            setPendingTriplet(score, false);
            pressDuration(score, DurationType::V_HALF);
            EXPECT_TRUE(score->sanityCheck());
            EXPECT_EQ(rhythm(measureAt(score, 0)), dots == 1 ? "3:3[4 r4 r4] r4" : "3:7[8 r8 r8] r8");
            EXPECT_FALSE(is.pendingTuplet());
            EXPECT_EQ(is.duration().type(), dots == 1 ? DurationType::V_QUARTER : DurationType::V_EIGHTH);
            EXPECT_EQ(is.duration().dots(), 0);

            delete score;
        }
    }
}

TEST_F(Engraving_TupletTests, pendingTupletDottedDoesNotFit)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // a half note, then a dotted quarter triplet would cross the barline: nothing is entered
        pressDuration(score, DurationType::V_HALF);
        setPendingTriplet(score, true);
        is.setDots(1);
        EXPECT_EQ(editErrorFromRet(pressDuration(score, DurationType::V_QUARTER)), EditError::NO_SPACE_FOR_TUPLET);
        EXPECT_EQ(rhythm(measureAt(score, 0)), "2 r2");
        EXPECT_TRUE(is.pendingTupletHere());

        // a double-dotted eighth triplet fits
        is.setDots(2);
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_TRUE(score->sanityCheck());
        EXPECT_EQ(rhythm(measureAt(score, 0)), "2 3:2[8.. r8.. r8..] r16");

        delete score;
    }
}

TEST_F(Engraving_TupletTests, pendingTupletDottedUndo)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        for (int dots : { 1, 2 }) {
            MasterScore* score = pendingTupletScore(method);
            ASSERT_TRUE(score);
            InputState& is = score->inputState();
            const std::string dotted = dots == 1 ? "8." : "8..";
            const std::string after = dots == 1 ? " r8 r2" : " r16 r2";

            is.setDots(dots);
            setPendingTriplet(score, true);
            pressDuration(score, DurationType::V_EIGHTH);
            pressDuration(score, DurationType::V_EIGHTH);
            pressDuration(score, DurationType::V_EIGHTH);
            EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[" + dotted + " " + dotted + " " + dotted + "]" + after);

            // undoing the first note takes the tuplet away too, and the dotted tuplet waits again
            score->undoRedo(true, nullptr);
            score->undoRedo(true, nullptr);
            score->undoRedo(true, nullptr);
            EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
            EXPECT_TRUE(is.pendingTupletHere());
            EXPECT_EQ(is.duration().dots(), dots);
            pressDuration(score, DurationType::V_EIGHTH);
            EXPECT_TRUE(score->sanityCheck());
            EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[" + dotted + " r" + dotted + " r" + dotted + "]" + after);

            delete score;
        }
    }
}

//-----------------------------------------
//    tupletPreview
//     the tuplet that the next note or rest creates, shown while
//     note input waits
//-----------------------------------------

TEST_F(Engraving_TupletTests, tupletPreviewPending)
{
    for (NoteEntryMethod method : { NoteEntryMethod::BY_DURATION, NoteEntryMethod::RHYTHM }) {
        MasterScore* score = pendingTupletScore(method);
        ASSERT_TRUE(score);
        InputState& is = score->inputState();

        // nothing waits
        EXPECT_FALSE(NoteInput::tupletPreview(score));

        // a triplet waits for the next duration
        setPendingTriplet(score, true);
        std::optional<TupletPreview> preview = NoteInput::tupletPreview(score);
        ASSERT_TRUE(preview);
        EXPECT_EQ(preview->levels.back().ratio, Fraction(3, 2));
        EXPECT_EQ(preview->levels.back().numberType, TupletNumberType::SHOW_NUMBER);

        // the next duration adds it
        pressDuration(score, DurationType::V_EIGHTH);
        EXPECT_FALSE(NoteInput::tupletPreview(score));

        // after the triplet, with the number type it was asked for
        pressDuration(score, DurationType::V_EIGHTH);
        pressDuration(score, DurationType::V_EIGHTH);
        for (TupletNumberType numberType : { TupletNumberType::SHOW_RELATION, TupletNumberType::NO_TEXT }) {
            setPendingTriplet(score, true);
            PendingTuplet pending = *is.pendingTuplet();
            pending.numberType = numberType;
            is.setPendingTuplet(pending);
            preview = NoteInput::tupletPreview(score);
            ASSERT_TRUE(preview);
            EXPECT_EQ(preview->levels.back().numberType, numberType);
        }

        // moving away cancels it
        is.setSegment(score->tick2segment(Fraction(1, 2), false, SegmentType::ChordRest));
        EXPECT_FALSE(NoteInput::tupletPreview(score));

        // divided, the ratio follows the input duration: a dotted half gives 3:3
        TDuration dottedHalf(DurationType::V_HALF);
        dottedHalf.setDots(1);
        is.setDuration(dottedHalf);
        setPendingTriplet(score, false);
        preview = NoteInput::tupletPreview(score);
        ASSERT_TRUE(preview);
        EXPECT_EQ(preview->levels.back().ratio, Fraction(3, 3));

        // a duration it can't divide still shows its number: 7:6 dividing a quarter
        is.setDuration(DurationType::V_QUARTER);
        setPendingTuplet(score, Fraction(7, 6), false);
        PendingTuplet pending = *is.pendingTuplet();
        pending.autoBaseLen = false;
        is.setPendingTuplet(pending);
        preview = NoteInput::tupletPreview(score);
        ASSERT_TRUE(preview);
        EXPECT_EQ(preview->levels.back().ratio, Fraction(7, 6));

        delete score;
    }
}

TEST_F(Engraving_TupletTests, tupletPreviewPendingBeyondScore)
{
    MasterScore* score = pendingTupletScore();
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // past the last measure, where the next duration appends a measure
    is.setSegment(score->lastMeasure()->first(SegmentType::ChordRest));
    is.setBeyondScore(true);
    setPendingTriplet(score, true);
    std::optional<TupletPreview> preview = NoteInput::tupletPreview(score);
    ASSERT_TRUE(preview);
    EXPECT_EQ(preview->levels.back().ratio, Fraction(3, 2));

    delete score;
}
