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
//    pending tuplets in By note name input
//     the tuplet waits, sized by the input duration, and
//     the next note or rest adds it, in an empty 4/4 score
//-----------------------------------------

TEST_F(Engraving_TupletTests, pendingTupletNoteName)
{
    // [GIVEN] By note name input, with an eighth
    MasterScore* score = pendingTupletScore(NoteEntryMethod::BY_NOTE_NAME);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setDuration(DurationType::V_EIGHTH);

    // [WHEN] The triplet command is given
    ASSERT_TRUE(waitForTuplet(score, true));

    // [THEN] Nothing is added: the triplet waits for the next note, with an eighth as its note value
    EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
    EXPECT_TRUE(is.pendingTupletHere());
    EXPECT_EQ(is.duration().type(), DurationType::V_EIGHTH);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameLetter)
{
    // [GIVEN] An eighth triplet waiting
    MasterScore* score = noteNameTupletScore(DurationType::V_EIGHTH);
    ASSERT_TRUE(score);

    // [WHEN] A letter is entered
    enterLetter(score);

    // [THEN] The note takes up the triplet
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 r8 r8] r4 r2");
    EXPECT_FALSE(score->inputState().pendingTuplet());
    EXPECT_EQ(score->inputState().tick(), Fraction(1, 12));

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameCannotDivide)
{
    // [GIVEN] By note name input, with a quarter
    MasterScore* score = pendingTupletScore(NoteEntryMethod::BY_NOTE_NAME);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setDuration(DurationType::V_QUARTER);

    // [WHEN] 7:6 is asked for, dividing the quarter
    PendingTuplet pending;
    pending.ratio = Fraction(7, 6);
    const muse::Ret ret = NoteInput::setPendingTuplet(score, pending);

    // [THEN] A quarter can't be divided into six, so no tuplet waits
    EXPECT_EQ(editErrorFromRet(ret), EditError::TUPLET_RATIO_NOT_POSSIBLE);
    EXPECT_FALSE(is.pendingTuplet());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameCancel)
{
    // [GIVEN] A quarter divided into a triplet: the input duration is its note value, an eighth
    MasterScore* score = noteNameTupletScore(DurationType::V_QUARTER, false);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    ASSERT_EQ(is.duration().type(), DurationType::V_EIGHTH);

    // [WHEN] It is cancelled
    NoteInput::cancelPendingTuplet(score);

    // [THEN] The quarter that sized it comes back
    EXPECT_FALSE(is.pendingTuplet());
    EXPECT_EQ(is.duration().type(), DurationType::V_QUARTER);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameCancelAfterAskedAgain)
{
    // [GIVEN] A quarter divided into a triplet, which is asked for again with the quarter
    MasterScore* score = noteNameTupletScore(DurationType::V_QUARTER, false);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    pressDuration(score, DurationType::V_QUARTER);
    ASSERT_TRUE(waitForTuplet(score, false));
    ASSERT_TRUE(is.pendingTuplet()->nested.empty());
    ASSERT_EQ(is.duration().type(), DurationType::V_EIGHTH);

    // [WHEN] It is cancelled
    NoteInput::cancelPendingTuplet(score);

    // [THEN] The quarter that sized the first one comes back
    EXPECT_FALSE(is.pendingTuplet());
    EXPECT_EQ(is.duration().type(), DurationType::V_QUARTER);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDivided)
{
    // [GIVEN] A quarter divided into a triplet
    MasterScore* score = noteNameTupletScore(DurationType::V_QUARTER, false);
    ASSERT_TRUE(score);

    // [WHEN] A letter is entered
    enterLetter(score);

    // [THEN] The quarter is divided into three eighths
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8 r8 r8] r4 r2");
    EXPECT_EQ(score->inputState().duration().type(), DurationType::V_EIGHTH);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDurationForFirstNote)
{
    // [GIVEN] An eighth triplet waiting, then a quarter
    MasterScore* score = noteNameTupletScore(DurationType::V_EIGHTH);
    ASSERT_TRUE(score);
    pressDuration(score, DurationType::V_QUARTER);

    // [WHEN] A letter is entered
    enterLetter(score);

    // [THEN] The quarter is the first note of the eighth triplet, not a quarter triplet
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[4 r8] r4 r2");
    EXPECT_EQ(score->inputState().duration().type(), DurationType::V_QUARTER);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameAskedAgain)
{
    // [GIVEN] An eighth triplet waiting
    MasterScore* score = noteNameTupletScore(DurationType::V_EIGHTH);
    ASSERT_TRUE(score);

    // [WHEN] The quintuplet command is given, then a letter
    ASSERT_TRUE(waitForTuplet(score, true, Fraction(5, 4)));
    enterLetter(score);

    // [THEN] An eighth quintuplet replaces the triplet: the same duration keeps what sized it
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "5:4[8 r8 r8 r8 r8] r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameAskedAgainDotted)
{
    // [GIVEN] A dotted eighth triplet waiting
    MasterScore* score = noteNameTupletScore(DurationTypeWithDots(DurationType::V_EIGHTH, 1));
    ASSERT_TRUE(score);

    // [WHEN] The quintuplet command is given, then a letter
    ASSERT_TRUE(waitForTuplet(score, true, Fraction(5, 4)));
    enterLetter(score);

    // [THEN] A dotted eighth quintuplet replaces the triplet
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "5:4[8. r8. r8. r8. r8.] r4");
    EXPECT_EQ(score->inputState().duration(), TDuration(DurationTypeWithDots(DurationType::V_EIGHTH, 1)));

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameAskedAgainWithNewDuration)
{
    // [GIVEN] An eighth triplet waiting, then a quarter
    MasterScore* score = noteNameTupletScore(DurationType::V_EIGHTH);
    ASSERT_TRUE(score);
    pressDuration(score, DurationType::V_QUARTER);

    // [WHEN] The triplet command is given again, then a letter
    ASSERT_TRUE(waitForTuplet(score, true));
    enterLetter(score);

    // [THEN] A quarter triplet replaces the eighth triplet
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[4 r4 r4] r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDividedAskedAgain)
{
    // [GIVEN] A quarter divided into a triplet
    MasterScore* score = noteNameTupletScore(DurationType::V_QUARTER, false);
    ASSERT_TRUE(score);

    // [WHEN] The quarter and the quintuplet command are given, then a letter
    pressDuration(score, DurationType::V_QUARTER);
    ASSERT_TRUE(waitForTuplet(score, false, Fraction(5, 4)));
    enterLetter(score);

    // [THEN] The quarter is divided into five instead
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "5:4[16 r16 r16 r16 r16] r4 r2");
    EXPECT_EQ(score->inputState().duration().type(), DurationType::V_16TH);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDoesNotFit)
{
    // [GIVEN] A quarter triplet waiting on beat 4, which doesn't fit
    MasterScore* score = noteNameBeat4Score();
    ASSERT_TRUE(score);
    ASSERT_TRUE(waitForTuplet(score, true));
    ASSERT_FALSE(NoteInput::pendingTupletFitsHere(score));

    // [WHEN] A letter is entered
    const muse::Ret ret = enterLetter(score);

    // [THEN] It is refused, and the triplet keeps waiting
    EXPECT_EQ(editErrorFromRet(ret), EditError::NO_SPACE_FOR_TUPLET);
    EXPECT_EQ(rhythm(measureAt(score, 0)), "2 4 r4");
    EXPECT_TRUE(score->inputState().pendingTupletHere());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDoesNotFitAskedAgain)
{
    // [GIVEN] A quarter triplet waiting on beat 4, which doesn't fit
    MasterScore* score = noteNameBeat4Score();
    ASSERT_TRUE(score);
    ASSERT_TRUE(waitForTuplet(score, true));

    // [WHEN] An eighth and the triplet command are given, then a letter
    pressDuration(score, DurationType::V_EIGHTH);
    ASSERT_TRUE(waitForTuplet(score, true));
    enterLetter(score);

    // [THEN] An eighth triplet, which fits, replaces it
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "2 4 3:2[8 r8 r8]");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDoesNotFitUndo)
{
    // [GIVEN] A quarter triplet on beat 4, which doesn't fit, replaced by an eighth triplet that a letter took up
    MasterScore* score = noteNameBeat4Score();
    ASSERT_TRUE(score);
    ASSERT_TRUE(waitForTuplet(score, true));
    pressDuration(score, DurationType::V_EIGHTH);
    ASSERT_TRUE(waitForTuplet(score, true));
    enterLetter(score);

    // [WHEN] The note is undone
    score->undoRedo(true, nullptr);

    // [THEN] The eighth triplet waits again, not the one that didn't fit
    EXPECT_EQ(rhythm(measureAt(score, 0)), "2 4 r4");
    EXPECT_TRUE(score->inputState().pendingTupletHere());
    EXPECT_TRUE(NoteInput::pendingTupletFitsHere(score));

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameRest)
{
    // [GIVEN] An eighth triplet waiting
    MasterScore* score = noteNameTupletScore(DurationType::V_EIGHTH);
    ASSERT_TRUE(score);

    // [WHEN] A rest is entered
    enterRest(score);

    // [THEN] The rest takes up the triplet
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[r8 r8 r8] r4 r2");
    EXPECT_FALSE(score->inputState().pendingTuplet());
    EXPECT_EQ(score->inputState().tick(), Fraction(1, 12));

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameRestDoesNotFit)
{
    // [GIVEN] A quarter triplet waiting on beat 4, which doesn't fit
    MasterScore* score = noteNameBeat4Score();
    ASSERT_TRUE(score);
    ASSERT_TRUE(waitForTuplet(score, true));

    // [WHEN] A rest is entered
    const muse::Ret ret = enterRest(score);

    // [THEN] It is refused, and the triplet keeps waiting
    EXPECT_EQ(editErrorFromRet(ret), EditError::NO_SPACE_FOR_TUPLET);
    EXPECT_EQ(rhythm(measureAt(score, 0)), "2 4 r4");
    EXPECT_TRUE(score->inputState().pendingTupletHere());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameAddToChord)
{
    // [GIVEN] An eighth C, and an eighth triplet waiting after it
    MasterScore* score = pendingTupletScore(NoteEntryMethod::BY_NOTE_NAME);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setDuration(DurationType::V_EIGHTH);
    enterLetter(score);
    ASSERT_TRUE(waitForTuplet(score, true));

    // [WHEN] E is added to the chord
    enterLetter(score, 2, true);

    // [THEN] The triplet keeps waiting after the chord
    EXPECT_TRUE(is.pendingTupletHere());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "8 r8 r4 r2");
    EXPECT_EQ(toChord(chordRestAt(measureAt(score, 0), 0))->notes().size(), 2u);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDrumVoice)
{
    // [GIVEN] The drum set, and an eighth triplet waiting in voice 1
    MasterScore* score = drumScore();
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setDuration(DurationType::V_EIGHTH);
    ASSERT_TRUE(waitForTuplet(score, true));

    // [WHEN] A bass drum, which goes in voice 2, is entered
    enterDrum(score, 36);

    // [THEN] It takes the triplet to its own voice: no empty triplet in voice 1
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_FALSE(is.pendingTuplet());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
    EXPECT_EQ(rhythm(measureAt(score, 0), 1), "3:2[8 r8 r8] r4 r2");
    EXPECT_EQ(is.track(), 1);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDotAfterCommand)
{
    // [GIVEN] An eighth triplet waiting
    MasterScore* score = noteNameTupletScore(DurationType::V_EIGHTH);
    ASSERT_TRUE(score);

    // [WHEN] A dot is added, then a letter entered
    pressDot(score, 1);
    enterLetter(score);

    // [THEN] The first note is dotted, in the eighth triplet
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8. r16 r8] r4 r2");
    EXPECT_EQ(score->inputState().tick(), Fraction(1, 8));
    const ChordRest* first = chordRestAt(measureAt(score, 0), 0);
    ASSERT_TRUE(first);
    ASSERT_TRUE(first->tuplet());
    EXPECT_EQ(first->tuplet()->baseLen(), TDuration(DurationType::V_EIGHTH));

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDoubleDotAfterCommand)
{
    // [GIVEN] An eighth triplet waiting
    MasterScore* score = noteNameTupletScore(DurationType::V_EIGHTH);
    ASSERT_TRUE(score);

    // [WHEN] A double dot is added, then a letter entered
    pressDot(score, 2);
    enterLetter(score);

    // [THEN] The first note is double-dotted, in the eighth triplet
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8.. r32 r8] r4 r2");
    EXPECT_EQ(score->inputState().tick(), Fraction(7, 48));
    const ChordRest* first = chordRestAt(measureAt(score, 0), 0);
    ASSERT_TRUE(first);
    ASSERT_TRUE(first->tuplet());
    EXPECT_EQ(first->tuplet()->baseLen(), TDuration(DurationType::V_EIGHTH));

    delete score;
}

//-----------------------------------------
//    tupletPreview in By note name input
//     the tuplet waiting for a note, whose length is known
//-----------------------------------------

TEST_F(Engraving_TupletTests, tupletPreviewPendingNoteName)
{
    // [GIVEN] An eighth triplet waiting
    MasterScore* score = noteNameTupletScore(DurationType::V_EIGHTH);
    ASSERT_TRUE(score);

    // [WHEN] Its preview is asked for
    const std::optional<TupletPreview> preview = NoteInput::tupletPreview(score);

    // [THEN] Its length is known while it waits
    ASSERT_TRUE(preview);
    ASSERT_EQ(preview->levels.size(), 1u);
    EXPECT_EQ(preview->levels.back().ticks, Fraction(1, 4));
    EXPECT_EQ(preview->space, Fraction(1, 1));
    EXPECT_TRUE(preview->fits);
    EXPECT_TRUE(preview->sized);

    delete score;
}

TEST_F(Engraving_TupletTests, tupletPreviewPendingNoteNameDoesNotFit)
{
    // [GIVEN] A quarter triplet waiting on beat 4
    MasterScore* score = noteNameBeat4Score();
    ASSERT_TRUE(score);
    ASSERT_TRUE(waitForTuplet(score, true));

    // [WHEN] Its preview is asked for
    const std::optional<TupletPreview> preview = NoteInput::tupletPreview(score);

    // [THEN] It would cross the barline
    ASSERT_TRUE(preview);
    ASSERT_EQ(preview->levels.size(), 1u);
    EXPECT_EQ(preview->tick, Fraction(3, 4));
    EXPECT_EQ(preview->levels.back().ticks, Fraction(1, 2));
    EXPECT_EQ(preview->space, Fraction(1, 4));
    EXPECT_FALSE(preview->fits);

    delete score;
}

//-----------------------------------------
//    tuplets nested in a waiting tuplet in By note name
//     input: a tuplet command with a shorter duration than
//     the waiting tuplet's note value nests a tuplet in its
//     first note
//-----------------------------------------

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedWaits)
{
    // [GIVEN] A quarter triplet waiting
    MasterScore* score = noteNameTupletScore(DurationType::V_QUARTER, true);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // [WHEN] An eighth and the triplet command are given
    is.setDuration(DurationType::V_EIGHTH);
    ASSERT_TRUE(waitForTuplet(score, true));

    // [THEN] An eighth triplet waits in its first quarter, and nothing is added
    ASSERT_TRUE(is.pendingTupletHere());
    EXPECT_EQ(is.pendingTuplet()->nested.size(), 1u);
    EXPECT_TRUE(NoteInput::pendingTupletFitsHere(score));
    EXPECT_EQ(is.duration().type(), DurationType::V_EIGHTH);
    EXPECT_EQ(rhythm(measureAt(score, 0)), "R");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNested)
{
    // [GIVEN] An eighth triplet waiting in a quarter triplet
    MasterScore* score = nestedPendingTupletScore();
    ASSERT_TRUE(score);

    // [WHEN] C D E are entered
    enterLetter(score, 0);
    enterLetter(score, 1);
    enterLetter(score, 2);

    // [THEN] Both tuplets are added with the first note
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[ 3:2[8 8 8] r4 r4] r2");
    EXPECT_FALSE(score->inputState().pendingTuplet());
    EXPECT_EQ(score->inputState().tick(), Fraction(1, 6));
    const ChordRest* first = chordRestAt(measureAt(score, 0), 0);
    ASSERT_TRUE(first);
    ASSERT_TRUE(first->tuplet());
    ASSERT_TRUE(first->tuplet()->tuplet());
    EXPECT_EQ(first->tuplet()->baseLen(), TDuration(DurationType::V_EIGHTH));
    EXPECT_EQ(first->tuplet()->tuplet()->baseLen(), TDuration(DurationType::V_QUARTER));

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedDotted)
{
    // [GIVEN] A dotted eighth triplet waiting in a dotted quarter triplet
    MasterScore* score = nestedPendingTupletScore(DurationTypeWithDots(DurationType::V_QUARTER, 1),
                                                  DurationTypeWithDots(DurationType::V_EIGHTH, 1));
    ASSERT_TRUE(score);

    // [WHEN] C D E are entered
    enterLetter(score, 0);
    enterLetter(score, 1);
    enterLetter(score, 2);

    // [THEN] Both dotted tuplets are added with the first note
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[ 3:2[8. 8. 8.] r4. r4.] r4");
    EXPECT_EQ(score->inputState().tick(), Fraction(1, 4));

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedDoubleDotted)
{
    // [GIVEN] A double-dotted eighth triplet waiting in a double-dotted quarter triplet
    MasterScore* score = nestedPendingTupletScore(DurationTypeWithDots(DurationType::V_QUARTER, 2),
                                                  DurationTypeWithDots(DurationType::V_EIGHTH, 2));
    ASSERT_TRUE(score);

    // [WHEN] C D E are entered
    enterLetter(score, 0);
    enterLetter(score, 1);
    enterLetter(score, 2);

    // [THEN] Both double-dotted tuplets are added with the first note
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[ 3:2[8.. 8.. 8..] r4.. r4..] r8");
    EXPECT_EQ(score->inputState().tick(), Fraction(7, 24));

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedUndo)
{
    // [GIVEN] An eighth triplet in a quarter triplet, which a letter took up
    MasterScore* score = nestedPendingTupletScore();
    ASSERT_TRUE(score);
    enterLetter(score);

    // [WHEN] The note is undone
    score->undoRedo(true, nullptr);

    // [THEN] Both tuplets go, and both wait again
    EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
    ASSERT_TRUE(score->inputState().pendingTupletHere());
    EXPECT_EQ(score->inputState().pendingTuplet()->nested.size(), 1u);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedCancel)
{
    // [GIVEN] An eighth triplet waiting in a quarter triplet
    MasterScore* score = nestedPendingTupletScore();
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // [WHEN] It is cancelled
    NoteInput::cancelPendingTuplet(score);

    // [THEN] Only the inner triplet goes: the outer one still waits, with its note value
    ASSERT_TRUE(is.pendingTupletHere());
    EXPECT_TRUE(is.pendingTuplet()->nested.empty());
    EXPECT_EQ(is.duration().type(), DurationType::V_QUARTER);
    const std::optional<TupletPreview> preview = NoteInput::tupletPreview(score);
    ASSERT_TRUE(preview);
    EXPECT_EQ(preview->levels.size(), 1u);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedCancelAllLevels)
{
    // [GIVEN] An eighth triplet waiting in a quarter triplet
    MasterScore* score = nestedPendingTupletScore();
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // [WHEN] All levels are cancelled, as when the input position moves away
    NoteInput::cancelPendingTuplet(score, true);

    // [THEN] Nothing waits, and the quarter that sized the outer triplet comes back
    EXPECT_FALSE(is.pendingTuplet());
    EXPECT_EQ(is.duration().type(), DurationType::V_QUARTER);

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedUndoAfterEscape)
{
    // [GIVEN] An eighth triplet in a quarter triplet: Escape cancels the inner one, and a letter takes up the outer one
    MasterScore* score = nestedPendingTupletScore();
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.forgetPendingTuplets();
    NoteInput::cancelPendingTuplet(score);
    ASSERT_TRUE(is.pendingTupletHere());
    ASSERT_TRUE(is.pendingTuplet()->nested.empty());
    enterLetter(score);
    ASSERT_EQ(rhythm(measureAt(score, 0)), "3:2[4 r4 r4] r2");

    // [WHEN] The note is undone
    score->undoRedo(true, nullptr);

    // [THEN] The outer triplet waits again, without the inner one
    EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
    ASSERT_TRUE(is.pendingTupletHere());
    EXPECT_TRUE(is.pendingTuplet()->nested.empty());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedAskedAgain)
{
    // [GIVEN] An eighth triplet waiting in a quarter triplet
    MasterScore* score = nestedPendingTupletScore();
    ASSERT_TRUE(score);

    // [WHEN] The quintuplet command is given, then a letter
    ASSERT_TRUE(waitForTuplet(score, true, Fraction(5, 4)));
    ASSERT_EQ(score->inputState().pendingTuplet()->nested.size(), 1u);
    enterLetter(score);

    // [THEN] An eighth quintuplet replaces the inner triplet only
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[ 5:4[8 r8 r8 r8 r8] r4] r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedAskedAgainNotShorter)
{
    // [GIVEN] An eighth triplet waiting in a quarter triplet
    MasterScore* score = nestedPendingTupletScore();
    ASSERT_TRUE(score);

    // [WHEN] A quarter and the triplet command are given, then a letter
    pressDuration(score, DurationType::V_QUARTER);
    ASSERT_TRUE(waitForTuplet(score, true));
    ASSERT_EQ(score->inputState().pendingTuplet()->nested.size(), 1u);
    enterLetter(score);

    // [THEN] A quarter triplet replaces the inner triplet: it isn't shorter, so it doesn't nest
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[ 3:2[4 r4 r4] r4] r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedAskedAgainDoesNotFit)
{
    // [GIVEN] An eighth triplet waiting in a quarter triplet, replaced by a half triplet
    MasterScore* score = nestedPendingTupletScore();
    ASSERT_TRUE(score);
    pressDuration(score, DurationType::V_HALF);
    ASSERT_TRUE(waitForTuplet(score, true));
    ASSERT_FALSE(NoteInput::pendingTupletFitsHere(score));

    // [WHEN] A letter is entered
    const muse::Ret ret = enterLetter(score);

    // [THEN] A half triplet doesn't fit in the quarter triplet: it is refused
    EXPECT_EQ(editErrorFromRet(ret), EditError::NO_SPACE_FOR_TUPLET);
    EXPECT_EQ(rhythm(measureAt(score, 0)), "R");
    EXPECT_TRUE(score->inputState().pendingTupletHere());

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedThird)
{
    // [GIVEN] An eighth triplet waiting in a quarter triplet
    MasterScore* score = nestedPendingTupletScore();
    ASSERT_TRUE(score);

    // [WHEN] A 16th and the triplet command are given, then a letter
    pressDuration(score, DurationType::V_16TH);
    ASSERT_TRUE(waitForTuplet(score, true));
    ASSERT_EQ(score->inputState().pendingTuplet()->nested.size(), 2u);
    enterLetter(score);

    // [THEN] A 16th triplet goes in the eighth triplet
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[ 3:2[ 3:2[16 r16 r16] r8 r8] r4 r4] r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedDivided)
{
    // [GIVEN] A quarter divided into a triplet
    MasterScore* score = noteNameTupletScore(DurationType::V_QUARTER, false);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // [WHEN] A 16th is divided into a triplet, then a letter entered
    is.setDuration(DurationType::V_16TH);
    ASSERT_TRUE(waitForTuplet(score, false));
    ASSERT_EQ(is.pendingTuplet()->nested.size(), 1u);
    EXPECT_EQ(is.duration().type(), DurationType::V_32ND);
    enterLetter(score);

    // [THEN] Three 32nds in the time of a 16th go in the first eighth
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[ 3:2[32 r32 r32] r16 r8 r8] r4 r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedDividedNoteValue)
{
    // [GIVEN] A quarter divided into a triplet: the input duration is its note value, an eighth
    MasterScore* score = noteNameTupletScore(DurationType::V_QUARTER, false);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // [WHEN] The triplet command is given again, then a letter
    ASSERT_TRUE(waitForTuplet(score, false));
    ASSERT_EQ(is.pendingTuplet()->nested.size(), 1u);
    EXPECT_EQ(is.duration().type(), DurationType::V_16TH);
    enterLetter(score);

    // [THEN] The first eighth is divided into three 16ths
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[ 3:2[16 r16 r16] r8 r8] r4 r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameNestedDividedOtherRatio)
{
    // [GIVEN] A quarter divided into a triplet: the input duration is its note value, an eighth
    MasterScore* score = noteNameTupletScore(DurationType::V_QUARTER, false);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // [WHEN] The quintuplet command is given, then a letter
    ASSERT_TRUE(waitForTuplet(score, false, Fraction(5, 4)));
    ASSERT_EQ(is.pendingTuplet()->nested.size(), 1u);
    EXPECT_EQ(is.duration().type(), DurationType::V_32ND);
    enterLetter(score);

    // [THEN] The first eighth is divided into five 32nds
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[ 5:4[32 r32 r32 r32 r32] r8 r8] r4 r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDottedDoesNotNest)
{
    // [GIVEN] An eighth triplet waiting
    MasterScore* score = noteNameTupletScore(DurationType::V_EIGHTH);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // [WHEN] A dotted eighth and the triplet command are given, then a letter
    is.setDuration(DurationTypeWithDots(DurationType::V_EIGHTH, 1));
    ASSERT_TRUE(waitForTuplet(score, true));
    EXPECT_TRUE(is.pendingTuplet()->nested.empty());
    enterLetter(score);

    // [THEN] A dotted eighth isn't shorter than an eighth: its triplet replaces the first
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8. r8. r8.] r8 r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletNoteNameDoubleDottedDoesNotNest)
{
    // [GIVEN] A dotted eighth triplet waiting
    MasterScore* score = noteNameTupletScore(DurationTypeWithDots(DurationType::V_EIGHTH, 1));
    ASSERT_TRUE(score);
    InputState& is = score->inputState();

    // [WHEN] A double-dotted eighth and the triplet command are given, then a letter
    is.setDuration(DurationTypeWithDots(DurationType::V_EIGHTH, 2));
    ASSERT_TRUE(waitForTuplet(score, true));
    EXPECT_TRUE(is.pendingTuplet()->nested.empty());
    enterLetter(score);

    // [THEN] A double-dotted eighth isn't shorter than a dotted one: its triplet replaces the first
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(measureAt(score, 0)), "3:2[8.. r8.. r8..] r16 r2");

    delete score;
}

TEST_F(Engraving_TupletTests, pendingTupletDurationNeverNests)
{
    // [GIVEN] By duration input, with a quarter triplet waiting
    MasterScore* score = pendingTupletScore(NoteEntryMethod::BY_DURATION);
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setDuration(DurationType::V_QUARTER);
    ASSERT_TRUE(waitForTuplet(score, true));

    // [WHEN] An eighth and the triplet command are given
    is.setDuration(DurationType::V_EIGHTH);
    ASSERT_TRUE(waitForTuplet(score, true));

    // [THEN] It replaces the waiting tuplet: tuplets nest only in By note name input
    ASSERT_TRUE(is.pendingTuplet());
    EXPECT_TRUE(is.pendingTuplet()->nested.empty());

    delete score;
}

TEST_F(Engraving_TupletTests, tupletPreviewPendingNested)
{
    // [GIVEN] An eighth triplet waiting in a quarter triplet
    MasterScore* score = nestedPendingTupletScore();
    ASSERT_TRUE(score);

    // [WHEN] Its preview is asked for
    const std::optional<TupletPreview> preview = NoteInput::tupletPreview(score);

    // [THEN] Two levels, from the outermost in, in score time
    ASSERT_TRUE(preview);
    ASSERT_EQ(preview->levels.size(), 2u);
    EXPECT_EQ(preview->levels[0].ticks, Fraction(1, 2));
    EXPECT_EQ(preview->levels[1].ticks, Fraction(1, 6));
    EXPECT_EQ(preview->levels[1].ratio, Fraction(3, 2));
    EXPECT_TRUE(preview->fits);

    delete score;
}
