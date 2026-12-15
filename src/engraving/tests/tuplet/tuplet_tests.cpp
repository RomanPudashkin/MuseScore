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

TEST_F(Engraving_TupletTests, join1)
{
    tuplet("tuplet1.mscx", "tuplet1-ref.mscx");
}

TEST_F(Engraving_TupletTests, split1)
{
    split("split1.mscx",   "split1-ref.mscx");
}

TEST_F(Engraving_TupletTests, split2)
{
    split("split2.mscx",   "split2-ref.mscx");
}

TEST_F(Engraving_TupletTests, split3)
{
    split("split3.mscx",   "split3-ref.mscx");
}

TEST_F(Engraving_TupletTests, split4)
{
    split("split4.mscx",   "split4-ref.mscx");
}

//---------------------------------------------------------
//   addStaff
//    Checks that after adding a staff the resulting
//    score is equal to the reference score
//---------------------------------------------------------

TEST_F(Engraving_TupletTests, addStaff)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "nestedTuplets_addStaff.mscx");
    ASSERT_TRUE(score);

    // add a staff to the existing staff
    // (copied and adapted from void MuseScore::editInstrList() in mscore/instrdialog.cpp)
    Staff* oldStaff   = score->staff(0);
    Staff* newStaff   = Factory::createStaff(oldStaff->part());
    newStaff->setPart(oldStaff->part());
    newStaff->initFromStaffType(oldStaff->staffType(Fraction(0, 1)));
    newStaff->setDefaultClefType(ClefTypeList(ClefType::F));
    KeySigEvent ke = oldStaff->keySigEvent(Fraction(0, 1));
    newStaff->setKey(Fraction(0, 1), ke);
    score->undoInsertStaff(newStaff, 0, true);

    EXPECT_TRUE(ScoreComp::saveCompareScore(score, "nestedTuplets_addStaff.mscx", TUPLET_DATA_DIR + "nestedTuplets_addStaff-ref.mscx"));
    delete score;
}

//-----------------------------------------
//    saveLoad
//     checks that properties persist after loading and saving
//-----------------------------------------
TEST_F(Engraving_TupletTests, saveLoad)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "save-load.mscx");
    ASSERT_TRUE(score);
    //simply load and save
    EXPECT_TRUE(ScoreComp::saveCompareScore(score, "save-load.mscx", TUPLET_DATA_DIR + "save-load.mscx"));
    delete score;
}

//-----------------------------------------
//    longNoteIntoSpaceLeft
//     a note or rest longer than the space left in a tuplet writes
//     all of that space as tuplet notes, even when it needs two values,
//     and continues with ordinary notes or in the next or outer tuplet
//-----------------------------------------

TEST_F(Engraving_TupletTests, longNoteIntoSpaceLeft)
{
    enterLongNotes("spaceLeft_longNote", {
        // 16th quintuplet: space left 5/16, two values
        { 0, 0, Fraction(1, 2), "5:4[4~ 16~] 8. r16 r2" },
        // eighth quintuplet: space left 5/8, two values
        { 1, 0, Fraction(1, 1), "5:4[2~ 8~] 4. r8" },
        // 16th quintuplet, a rest: space left 5/16, two values
        { 2, 0, Fraction(1, 2), "5:4[r4 r16] r8. r16 r2", true },
        // eighth quintuplet, a rest: space left 5/8, two values
        { 3, 0, Fraction(1, 1), "5:4[r2 r8] r4. r8", true },
        // 16th quintuplet from its 2nd note: space left 4/16
        { 4, 1, Fraction(1, 2), "5:4[r16 4~] 4 r2" },
        // 16th septuplet: space left 7/16
        { 5, 0, Fraction(1, 2), "7:4[4..~] 16 r16 r8 r2" },
        // spills from one eighth triplet into the next
        { 6, 0, Fraction(1, 1), "3:2[4.~] 3:2[4.~] 4 r4" },
        // 16th sextuplet from its 2nd note: space left 5/16
        { 7, 1, Fraction(1, 2), "6:4[r16 4~ 16~] 8. r16 r2" },
        // 9:8 16ths: space left 9/16
        { 8, 0, Fraction(1, 1), "9:8[2~ 16~] 4.. r16" },
        // two 16th quintuplets: two values in each
        { 9, 0, Fraction(1, 1), "5:4[4~ 16~] 5:4[4~ 16~] 4. r8" },
        // 5:3 eighths in 6/8: space left 5/8
        { 10, 0, Fraction(3, 4), "5:3[2~ 8~] 8 r8 r8" },
    });
}

//-----------------------------------------
//    longNoteIntoNestedSpaceLeft
//     the same, from the innermost of three nested tuplets,
//     continuing in the tuplets it is nested in,
//     and replacing a nested tuplet in its way as a whole
//-----------------------------------------

TEST_F(Engraving_TupletTests, longNoteIntoNestedSpaceLeft)
{
    enterLongNotes("spaceLeft_nested", {
        // half triplet > eighth quintuplet > 16th septuplet, from its 3rd note
        { 0, 2, Fraction(1, 1), "3:2[ 5:4[ 7:4[r16 r16 4~ 16~] 4.~] 4~ 16 r16 r8 r2]" },
        // the same nested tuplets, a rest
        { 1, 2, Fraction(1, 1), "3:2[ 5:4[ 7:4[r16 r16 r4 r16] r4.] r4 r16 r16 r8 r2]", true },
        // quarter quintuplet > eighth triplet > 32nd sextuplet, from its 2nd note
        { 2, 1, Fraction(1, 1), "5:4[ 3:2[ 6:4[r32 8~ 32~] 4~] 2~ 16. r32 r8 r4]" },
        // quarter quintuplet > two eighth triplets, from the 1st triplet's 3rd note into the 2nd triplet
        { 3, 2, Fraction(1, 2), "5:4[ 3:2[r8 r8 8~] 4. r8 r4 r4]" },
    });
}

//-----------------------------------------
//    nestedTupletsLengthen
//     lengthening a chord inside a tuplet over a nested tuplet
//     replaces the nested tuplet instead of overfilling the measure
//-----------------------------------------
TEST_F(Engraving_TupletTests, nestedTupletsLengthen)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "nestedTuplets_lengthen.mscx");
    ASSERT_TRUE(score);
    Measure* m1 = score->firstMeasure();

    // 9:8 eighth tuplet: three eighths, a nested eighth triplet, four eighths
    ASSERT_EQ(rhythm(m1), "9:8[8 8 8 3:2[8 8 8] 8 8 8 8]");
    Segment* s = m1->first(SegmentType::ChordRest);
    s = s->next(SegmentType::ChordRest)->next(SegmentType::ChordRest);
    ChordRest* third = toChordRest(s->element(0));
    ASSERT_TRUE(third && third->tuplet());

    // a quarter reaches into the nested triplet
    score->startCmd(TranslatableString::untranslatable("Engraving tuplet tests"));
    score->changeCRlen(third, TDuration(DurationType::V_QUARTER));
    score->endCmd();

    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(m1), "9:8[8 8 4 r8 8 8 8 8]");

    score->undoRedo(true, nullptr);
    EXPECT_EQ(rhythm(m1), "9:8[8 8 8 3:2[8 8 8] 8 8 8 8]");
    delete score;
}

TEST_F(Engraving_TupletTests, nestedTupletStartDoesNotSplitTuplet)
{
    // quarter, a quarter triplet starting with an eighth triplet, quarter
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        for (DurationType duration : { DurationType::V_QUARTER, DurationType::V_HALF, DurationType::V_QUARTER }) {
            is.setDuration(duration);
            NoteVal nval(60);
            NoteInput::addPitch(tx, score, nval, false);
        }
    });
    Measure* m1 = score->firstMeasure();
    auto crAt = [&](const Fraction& tick) {
        Segment* s = m1->findSegment(SegmentType::ChordRest, tick);
        return s ? toChordRest(s->element(0)) : nullptr;
    };
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        score->addTuplet(tx, crAt(Fraction(1, 4)), Fraction(3, 2), TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET);
    });
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        score->addTuplet(tx, crAt(Fraction(1, 4)), Fraction(3, 2), TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET);
    });
    ASSERT_EQ(rhythm(m1), "4 3:2[ 3:2[8 r8 r8] r4 r4] 4");

    // only the start of both tuplets doesn't split one
    Segment* start = m1->findSegment(SegmentType::ChordRest, Fraction(1, 4));
    EXPECT_FALSE(start->splitsTuplet());
    EXPECT_TRUE(m1->findSegment(SegmentType::ChordRest, Fraction(1, 4) + Fraction(1, 18))->splitsTuplet());
    EXPECT_TRUE(m1->findSegment(SegmentType::ChordRest, Fraction(1, 4) + Fraction(1, 6))->splitsTuplet());

    // Insert adds a quarter before the tuplets
    is.setNoteEntryMethod(NoteEntryMethod::TIMEWISE);
    is.setSegment(start);
    score->select(toChord(crAt(Fraction(1, 4)))->upNote());
    is.setTrack(0);
    is.setDuration(DurationType::V_QUARTER);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        NoteInput::addPitch(tx, score, NoteInputParams { 0 }, false, false);
    });
    EXPECT_EQ(rhythm(m1), "4 4 3:2[ 3:2[8 r8 r8] r4 r4] 4");
    score->undoRedo(true, nullptr);
    ASSERT_EQ(rhythm(m1), "4 3:2[ 3:2[8 r8 r8] r4 r4] 4");

    // the measure splits before the tuplets
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        SplitJoinMeasure::splitMeasure(tx, score, Fraction(1, 4));
    });
    m1 = score->firstMeasure();
    EXPECT_EQ(rhythm(m1), "4");
    EXPECT_EQ(rhythm(m1->nextMeasure()), "3:2[ 3:2[8 r8 r8] r4 r4] 4");
    EXPECT_TRUE(score->sanityCheck());

    delete score;
}

TEST_F(Engraving_TupletTests, insertTimeMovesLaterTuplets)
{
    // voice 1: four quarters; voice 2: an eighth triplet on beat 2
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_QUARTER);
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        for (int pitch : { 60, 62, 64, 65 }) {
            NoteVal nval(pitch);
            NoteInput::addPitch(tx, score, nval, false);
        }
    });
    is.setTrack(1);
    is.setSegment(score->tick2segment(Fraction(1, 4), false, SegmentType::ChordRest));
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        NoteVal nval(55);
        Note* note = NoteInput::addPitch(tx, score, nval, false);
        score->addTuplet(tx, note->chord(), Fraction(3, 2), TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET);
    });
    Measure* m1 = score->firstMeasure();
    ChordRest* first = toChordRest(m1->findSegment(SegmentType::ChordRest, Fraction(1, 4))->element(1));
    ASSERT_TRUE(first && first->tuplet());
    Tuplet* tuplet = first->tuplet();
    ASSERT_EQ(tuplet->tick(), Fraction(1, 4));

    // a quarter inserted on beat 1 moves the triplet to beat 3
    is.setTrack(0);
    is.setNoteEntryMethod(NoteEntryMethod::TIMEWISE);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    score->select(toChord(is.cr())->upNote());
    is.setTrack(0);
    is.setDuration(DurationType::V_QUARTER);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        NoteInput::addPitch(tx, score, NoteInputParams { 0 }, false, false);
    });
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(m1->ticks(), Fraction(5, 4));
    EXPECT_EQ(first->tick(), Fraction(2, 4));
    EXPECT_EQ(tuplet->tick(), Fraction(2, 4));

    score->undoRedo(true, nullptr);
    EXPECT_EQ(tuplet->tick(), Fraction(1, 4));
    score->undoRedo(false, nullptr);
    EXPECT_EQ(tuplet->tick(), Fraction(2, 4));

    // deleting the triplet leaves a rest in its place
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        score->cmdDeleteTuplet(tuplet, true);
    });
    EXPECT_TRUE(score->sanityCheck());
    Segment* segment = m1->findSegment(SegmentType::ChordRest, Fraction(2, 4));
    ASSERT_TRUE(segment);
    ChordRest* rest = toChordRest(segment->element(1));
    ASSERT_TRUE(rest);
    EXPECT_TRUE(rest->isRest());
    EXPECT_EQ(rest->ticks(), Fraction(1, 4));

    delete score;
}

TEST_F(Engraving_TupletTests, insertTimeThenDeleteTupletKeepsMeasureComplete)
{
    // four quarters, the second made into an eighth triplet
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_QUARTER);
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        for (int pitch : { 60, 62, 64, 65 }) {
            NoteVal nval(pitch);
            NoteInput::addPitch(tx, score, nval, false);
        }
    });
    Measure* m1 = score->firstMeasure();
    Chord* second = toChord(m1->findSegment(SegmentType::ChordRest, Fraction(1, 4))->element(0));
    ASSERT_TRUE(second);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        score->addTuplet(tx, second, Fraction(3, 2), TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET);
    });
    ChordRest* tupletFirst = toChordRest(m1->findSegment(SegmentType::ChordRest, Fraction(1, 4))->element(0));
    ASSERT_TRUE(tupletFirst && tupletFirst->tuplet());
    Tuplet* tuplet = tupletFirst->tuplet();

    // a quarter inserted on beat 1 moves the triplet to beat 3
    is.setNoteEntryMethod(NoteEntryMethod::TIMEWISE);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    score->select(toChord(is.cr())->upNote());
    is.setTrack(0);
    is.setDuration(DurationType::V_QUARTER);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        NoteInput::addPitch(tx, score, NoteInputParams { 0 }, false, false);
    });
    ASSERT_EQ(m1->ticks(), Fraction(5, 4));

    // deleting the triplet leaves a rest on beat 3 and the first quarter on beat 2
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        score->cmdDeleteTuplet(tuplet, true);
    });
    EXPECT_TRUE(score->sanityCheck());
    ChordRest* beat2 = toChordRest(m1->findSegment(SegmentType::ChordRest, Fraction(1, 4))->element(0));
    ASSERT_TRUE(beat2 && beat2->isChord());
    EXPECT_EQ(toChord(beat2)->upNote()->pitch(), 60);
    Segment* beat3 = m1->findSegment(SegmentType::ChordRest, Fraction(2, 4));
    ASSERT_TRUE(beat3 && beat3->element(0));
    EXPECT_TRUE(beat3->element(0)->isRest());
    EXPECT_EQ(toChordRest(beat3->element(0))->ticks(), Fraction(1, 4));

    delete score;
}

TEST_F(Engraving_TupletTests, insertRefusedInTupletInOtherVoice)
{
    // voice 1: four quarters; voice 2: a quarter triplet on beats 1-2
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    ASSERT_NO_FATAL_FAILURE(enterQuarters(score, 0));
    ASSERT_NO_FATAL_FAILURE(addQuarterTriplet(score, 1));

    // Insert on beat 2 of voice 1 would split the triplet's second note
    muse::Ret ret;
    ASSERT_NO_FATAL_FAILURE(insertQuarter(score, 0, Fraction(1, 4), ret));
    EXPECT_EQ(editErrorFromRet(ret), EditError::CANNOT_INSERT_TUPLET);
    Measure* m1 = score->firstMeasure();
    EXPECT_EQ(m1->ticks(), Fraction(4, 4));
    EXPECT_EQ(rhythm(m1), "4 4 4 4");

    delete score;
}

TEST_F(Engraving_TupletTests, insertRefusedInTupletOnOtherStaff)
{
    // instrument 1: four quarters; instrument 2: a quarter triplet on beats 1-2
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "twoInstruments.mscx");
    ASSERT_TRUE(score);
    ASSERT_NO_FATAL_FAILURE(enterQuarters(score, 0));
    ASSERT_NO_FATAL_FAILURE(addQuarterTriplet(score, staff2track(1)));

    // Insert on beat 2 of instrument 1 would split the triplet's second note
    muse::Ret ret;
    ASSERT_NO_FATAL_FAILURE(insertQuarter(score, 0, Fraction(1, 4), ret));
    EXPECT_EQ(editErrorFromRet(ret), EditError::CANNOT_INSERT_TUPLET);
    Measure* m1 = score->firstMeasure();
    EXPECT_EQ(m1->ticks(), Fraction(4, 4));
    EXPECT_EQ(rhythm(m1), "4 4 4 4");

    delete score;
}

TEST_F(Engraving_TupletTests, insertInPartRefusedInTupletOnStaffNotInPart)
{
    // instrument 1: four quarters, with a part; instrument 2: a quarter triplet on beats 1-2
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "twoInstruments.mscx");
    ASSERT_TRUE(score);
    ASSERT_NO_FATAL_FAILURE(enterQuarters(score, 0));
    ASSERT_NO_FATAL_FAILURE(addQuarterTriplet(score, staff2track(1)));
    Score* part = TestUtils::createPart(score, 0);
    ASSERT_TRUE(part);

    // Insert on beat 2 in the part would split the triplet's second note in the main score
    muse::Ret ret;
    ASSERT_NO_FATAL_FAILURE(insertQuarter(part, 0, Fraction(1, 4), ret));
    EXPECT_EQ(editErrorFromRet(ret), EditError::CANNOT_INSERT_TUPLET);
    Measure* m1 = score->firstMeasure();
    EXPECT_EQ(m1->ticks(), Fraction(4, 4));
    EXPECT_EQ(rhythm(m1), "4 4 4 4");
    EXPECT_EQ(rhythm(part->firstMeasure()), "4 4 4 4");

    delete score;
}

TEST_F(Engraving_TupletTests, insertInPartRefusedInTupletUnderMainScoreMMRest)
{
    // instrument 2: a quarter triplet on beats 1-2, with a part; hidden in the main score,
    // where the empty instrument 1 lets a multimeasure rest cover the bar
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "twoInstruments.mscx");
    ASSERT_TRUE(score);
    ASSERT_NO_FATAL_FAILURE(addQuarterTriplet(score, staff2track(1)));
    InputState& is = score->inputState();
    is.setTrack(staff2track(1));
    is.setSegment(score->tick2segment(Fraction(1, 6), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_QUARTER);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        NoteVal nval(57);
        NoteInput::addPitch(tx, score, nval, false);
    });
    Score* part = TestUtils::createPart(score, 1);
    ASSERT_TRUE(part);
    score->parts().at(1)->setShow(false);
    score->style().set(Sid::createMultiMeasureRests, true);
    score->setLayoutAll();
    score->doLayout();
    ASSERT_TRUE(score->firstMeasure()->mmRest());

    // Insert on the triplet's second note in the part would split the triplet
    const std::string partRhythm = rhythm(part->firstMeasure());
    muse::Ret ret;
    ASSERT_NO_FATAL_FAILURE(insertQuarter(part, 0, Fraction(1, 6), ret));
    EXPECT_EQ(editErrorFromRet(ret), EditError::CANNOT_INSERT_TUPLET);
    EXPECT_EQ(score->firstMeasure()->ticks(), Fraction(4, 4));
    EXPECT_EQ(rhythm(part->firstMeasure()), partRhythm);

    delete score;
}

TEST_F(Engraving_TupletTests, insertMeasureMovesOuterTuplets)
{
    // a quarter triplet made of three eighth triplets, then a half
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_HALF);
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        for (int pitch : { 60, 62 }) {
            NoteVal nval(pitch);
            NoteInput::addPitch(tx, score, nval, false);
        }
    });
    auto crAt = [&](const Fraction& tick) {
        Segment* s = score->tick2segment(tick, false, SegmentType::ChordRest);
        return s ? toChordRest(s->element(0)) : nullptr;
    };
    for (const Fraction& tick : { Fraction(0, 1), Fraction(0, 1), Fraction(1, 6), Fraction(2, 6) }) {
        score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
            score->addTuplet(tx, crAt(tick), Fraction(3, 2), TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET);
        });
    }
    ASSERT_TRUE(crAt(Fraction(0, 1))->tuplet());
    Tuplet* outer = crAt(Fraction(0, 1))->tuplet()->tuplet();
    ASSERT_TRUE(outer);
    for (const DurationElement* element : outer->elements()) {
        ASSERT_TRUE(element->isTuplet());
    }

    // a measure inserted before moves the outer triplet along with the inner ones
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        score->insertMeasure(tx, score->firstMeasure());
    });
    EXPECT_EQ(outer->tick(), Fraction(1, 1));

    // deleting the outer triplet leaves a half rest in its place
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        score->cmdDeleteTuplet(outer, true);
    });
    EXPECT_TRUE(score->sanityCheck());
    ChordRest* rest = crAt(Fraction(1, 1));
    EXPECT_TRUE(rest && rest->isRest() && rest->ticks() == Fraction(1, 2));
    ChordRest* half = crAt(Fraction(3, 2));
    EXPECT_TRUE(half && half->isChord());
    auto insertedMeasureIsRest = [&]() {
        ChordRest* cr = crAt(Fraction(0, 1));
        return cr && cr->isRest() && cr->ticks() == Fraction(1, 1);
    };
    EXPECT_TRUE(insertedMeasureIsRest());

    score->undoRedo(true, nullptr);
    EXPECT_EQ(outer->tick(), Fraction(1, 1));
    EXPECT_TRUE(insertedMeasureIsRest());
    EXPECT_TRUE(score->sanityCheck());
    score->undoRedo(true, nullptr);
    EXPECT_EQ(outer->tick(), Fraction(0, 1));
    EXPECT_TRUE(score->sanityCheck());

    delete score;
}

//-----------------------------------------
//    deleteTupletSelection
//     deleting a tuplet selects the rest that replaces it
//-----------------------------------------
TEST_F(Engraving_TupletTests, deleteTupletSelection)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "tuplet1.mscx");
    ASSERT_TRUE(score);
    Measure* m2 = score->firstMeasure()->nextMeasure();
    ASSERT_TRUE(m2 && m2 != score->lastMeasure());

    // a triplet from the first chord of bar 2
    ChordRest* first = m2->first(SegmentType::ChordRest)->cr(0);
    ASSERT_TRUE(first && first->isChord());
    ASSERT_TRUE(createTuplet(3, first));
    Tuplet* tuplet = m2->first(SegmentType::ChordRest)->cr(0)->tuplet();
    ASSERT_TRUE(tuplet);
    Fraction tupletTick = tuplet->tick();

    score->select(tuplet);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving tuplet tests"), [&](Transaction& tx) {
        score->cmdDeleteSelection(tx);
    });

    ChordRest* selected = score->selection().firstChordRest();
    ASSERT_TRUE(selected);
    EXPECT_TRUE(selected->isRest());
    EXPECT_EQ(selected->measure(), m2);
    EXPECT_EQ(selected->tick(), tupletTick);
    EXPECT_FALSE(selected->tuplet());
    delete score;
}

//-----------------------------------------
//    deleteNestedTupletSelection
//     deleting a nested tuplet selects the rest that replaces it
//     in the outer tuplet
//-----------------------------------------
TEST_F(Engraving_TupletTests, deleteNestedTupletSelection)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "nestedTuplets_lengthen.mscx");
    ASSERT_TRUE(score);
    Measure* m1 = score->firstMeasure();
    ASSERT_EQ(rhythm(m1), "9:8[8 8 8 3:2[8 8 8] 8 8 8 8]");

    // the nested triplet starts on the 4th chord
    Segment* s = m1->first(SegmentType::ChordRest);
    for (int i = 0; i < 3; ++i) {
        s = s->next(SegmentType::ChordRest);
    }
    Tuplet* nested = s->cr(0)->tuplet();
    ASSERT_TRUE(nested && nested->tuplet());
    Tuplet* outer = nested->tuplet();
    Fraction nestedTick = nested->tick();

    score->select(nested);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Engraving tuplet tests"), [&](Transaction& tx) {
        score->cmdDeleteSelection(tx);
    });

    EXPECT_EQ(rhythm(m1), "9:8[8 8 8 r4 8 8 8 8]");
    ChordRest* selected = score->selection().firstChordRest();
    ASSERT_TRUE(selected);
    EXPECT_TRUE(selected->isRest());
    EXPECT_EQ(selected->tick(), nestedTick);
    EXPECT_EQ(selected->tuplet(), outer);
    delete score;
}

TEST_F(Engraving_TupletTests, removeTimeMovesLaterTuplets)
{
    // four quarters, the second made into an eighth triplet
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setDuration(DurationType::V_QUARTER);
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        for (int pitch : { 60, 62, 64, 65 }) {
            NoteVal nval(pitch);
            NoteInput::addPitch(tx, score, nval, false);
        }
    });
    Measure* m1 = score->firstMeasure();
    auto crAt = [&](const Fraction& tick) {
        Segment* s = m1->findSegment(SegmentType::ChordRest, tick);
        return s ? toChordRest(s->element(0)) : nullptr;
    };
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        score->addTuplet(tx, crAt(Fraction(1, 4)), Fraction(3, 2), TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET);
    });
    Tuplet* tuplet = crAt(Fraction(1, 4))->tuplet();
    ASSERT_TRUE(tuplet);

    // removing the first quarter moves the triplet to beat 1
    score->select(toChord(crAt(Fraction(0, 1)))->upNote());
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        score->cmdTimeDelete(tx);
    });
    EXPECT_TRUE(score->sanityCheck());
    ASSERT_EQ(rhythm(m1), "3:2[8 r8 r8] 4 4");
    EXPECT_EQ(tuplet->tick(), Fraction(0, 1));

    score->undoRedo(true, nullptr);
    EXPECT_EQ(tuplet->tick(), Fraction(1, 4));
    score->undoRedo(false, nullptr);
    EXPECT_EQ(tuplet->tick(), Fraction(0, 1));

    // deleting the triplet leaves a rest in its place
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        score->cmdDeleteTuplet(tuplet, true);
    });
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(m1), "r4 4 4");

    delete score;
}

TEST_F(Engraving_TupletTests, removeInsertedTimeMovesNestedTupletsBack)
{
    // quarter, a quarter triplet starting with an eighth triplet, quarter
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    InputState& is = score->inputState();
    is.setTrack(0);
    is.setSegment(score->tick2segment(Fraction(0, 1), false, SegmentType::ChordRest));
    is.setNoteEntryMode(true);
    is.setNoteEntryMethod(NoteEntryMethod::BY_DURATION);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        for (DurationType duration : { DurationType::V_QUARTER, DurationType::V_HALF, DurationType::V_QUARTER }) {
            is.setDuration(duration);
            NoteVal nval(60);
            NoteInput::addPitch(tx, score, nval, false);
        }
    });
    Measure* m1 = score->firstMeasure();
    auto crAt = [&](const Fraction& tick) {
        Segment* s = m1->findSegment(SegmentType::ChordRest, tick);
        return s ? toChordRest(s->element(0)) : nullptr;
    };
    for (int i = 0; i < 2; ++i) {
        score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
            score->addTuplet(tx, crAt(Fraction(1, 4)), Fraction(3, 2), TupletNumberType::SHOW_NUMBER, TupletBracketType::AUTO_BRACKET);
        });
    }
    ASSERT_EQ(rhythm(m1), "4 3:2[ 3:2[8 r8 r8] r4 r4] 4");
    Tuplet* inner = crAt(Fraction(1, 4))->tuplet();
    ASSERT_TRUE(inner && inner->tuplet());
    Tuplet* outer = inner->tuplet();

    // Insert adds a quarter on beat 1, then removing it moves both tuplets back to beat 2
    is.setNoteEntryMethod(NoteEntryMethod::TIMEWISE);
    is.setSegment(m1->first(SegmentType::ChordRest));
    score->select(toChord(crAt(Fraction(0, 1)))->upNote());
    is.setTrack(0);
    is.setDuration(DurationType::V_QUARTER);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        NoteInput::addPitch(tx, score, NoteInputParams { 0 }, false, false);
    });
    ASSERT_EQ(rhythm(m1), "4 4 3:2[ 3:2[8 r8 r8] r4 r4] 4");
    ASSERT_EQ(outer->tick(), Fraction(2, 4));
    is.setNoteEntryMode(false);
    score->select(toChord(crAt(Fraction(0, 1)))->upNote());
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        score->cmdTimeDelete(tx);
    });
    EXPECT_TRUE(score->sanityCheck());
    ASSERT_EQ(rhythm(m1), "4 3:2[ 3:2[8 r8 r8] r4 r4] 4");
    EXPECT_EQ(outer->tick(), Fraction(1, 4));
    EXPECT_EQ(inner->tick(), Fraction(1, 4));

    // deleting the outer triplet leaves a rest in its place
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        score->cmdDeleteTuplet(outer, true);
    });
    EXPECT_TRUE(score->sanityCheck());
    EXPECT_EQ(rhythm(m1), "4 r4 r4 4");

    delete score;
}

//-----------------------------------------
//    nestedTupletsAvoidEachOther
//     an outer tuplet's bracket or lone number clears
//     the brackets of the tuplets nested inside it
//-----------------------------------------

TEST_F(Engraving_TupletTests, nestedTupletsAvoidEachOther)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    // E4 F4 G4: stems up, all tuplets above
    Measure* m1 = score->firstMeasure();
    Tuplet* outer = addNestedTriplets(m1, { 64, 65, 67 });
    ASSERT_TRUE(outer);

    // nested tuplets with a bracket and no number
    for (DurationElement* e : outer->elements()) {
        changeProperty(toTuplet(e), Pid::NUMBER_TYPE, int(TupletNumberType::NO_TEXT));
        changeProperty(toTuplet(e), Pid::BRACKET_TYPE, int(TupletBracketType::SHOW_BRACKET));
    }
    auto expectOuterClear = [&]() {
        const Shape outerShape = outer->shape().translated(outer->pagePos());
        for (const DurationElement* e : outer->elements()) {
            const Tuplet* inner = toTuplet(e);
            EXPECT_TRUE(inner->hasBracket());
            EXPECT_FALSE(outerShape.intersects(inner->shape().translated(inner->pagePos())));
        }
    };

    // the outer tuplet with a bracket and no number
    changeProperty(outer, Pid::NUMBER_TYPE, int(TupletNumberType::NO_TEXT));
    changeProperty(outer, Pid::BRACKET_TYPE, int(TupletBracketType::SHOW_BRACKET));
    ASSERT_TRUE(outer->hasBracket());
    expectOuterClear();

    // the outer tuplet with a number and no bracket
    changeProperty(outer, Pid::NUMBER_TYPE, int(TupletNumberType::SHOW_NUMBER));
    changeProperty(outer, Pid::BRACKET_TYPE, int(TupletBracketType::SHOW_NO_BRACKET));
    ASSERT_FALSE(outer->hasBracket());
    ASSERT_TRUE(outer->number());
    expectOuterClear();

    delete score;
}

//-----------------------------------------
//    nestedTupletsOuterBracketInvisible
//     invisible nested tuplets don't give the outer tuplet a bracket
//-----------------------------------------

TEST_F(Engraving_TupletTests, nestedTupletsOuterBracketInvisible)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    // E4 F4 G4: stems up, all nine notes under one beam
    Tuplet* outer = addNestedTriplets(score->firstMeasure(), { 64, 65, 67 });
    ASSERT_TRUE(outer);
    ASSERT_TRUE(outer->hasBracket());

    for (DurationElement* e : outer->elements()) {
        changeProperty(toTuplet(e), Pid::VISIBLE, false);
    }
    EXPECT_FALSE(outer->hasBracket());

    delete score;
}

//-----------------------------------------
//    nestedTupletsOuterBracketCrossStaff
//     where a nested note is cross-staff, the nested tuplets
//     don't give the outer tuplet a bracket
//-----------------------------------------

TEST_F(Engraving_TupletTests, nestedTupletsOuterBracketCrossStaff)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    addSecondStaff(score, false);
    // D4 E4 F4: stems up, all nine notes under one beam
    Measure* m1 = score->firstMeasure();
    Tuplet* outer = addNestedTriplets(m1, { 62, 64, 65 });
    ASSERT_TRUE(outer);

    // the second and third nested triplets moved to the staff below, still above their notes
    moveToStaffBelow(m1, 3, 9);
    ASSERT_TRUE(outer->cross());
    ASSERT_EQ(toChord(chordRestAt(m1, 0))->beam(), toChord(chordRestAt(m1, 8))->beam());
    ASSERT_TRUE(outer->isUp());
    ASSERT_TRUE(toTuplet(outer->elements().at(2))->isUp());
    EXPECT_FALSE(outer->hasBracket());

    delete score;
}

//-----------------------------------------
//    nestedTupletsOuterDirectionCrossStaffGroup
//     where any note of a nested group is cross-staff, a tuplet in it without cross-staff notes
//     doesn't take its side from its nested chords
//-----------------------------------------

TEST_F(Engraving_TupletTests, nestedTupletsOuterDirectionCrossStaffGroup)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    addSecondStaff(score, false);
    // three levels: a half-note triplet whose first two notes are quarter triplets of eighth triplets,
    // the first one D4 E4 F4, the second one D5 E5 F5 with its own beam: stems down
    Measure* m1 = score->firstMeasure();
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        score->setNoteRest(m1->first(SegmentType::ChordRest), 0, NoteVal(62), Fraction(1, 1));
    });
    ASSERT_TRUE(addTuplet(chordRestAt(m1, 0), Fraction(3, 2), DurationType::V_HALF));
    for (size_t start : { size_t(0), size_t(9) }) {
        ASSERT_TRUE(addTuplet(chordRestAt(m1, start), Fraction(3, 2), DurationType::V_QUARTER));
        for (size_t i = start; i < start + 9; i += 3) {
            ASSERT_TRUE(addTuplet(chordRestAt(m1, i), Fraction(3, 2), DurationType::V_EIGHTH));
        }
    }
    const int pitches[] = { 62, 64, 65, 74, 76, 77 };
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        for (size_t i = 0; i < 18; ++i) {
            score->setNoteRest(chordRestAt(m1, i)->segment(), 0, NoteVal(pitches[i % 3 + (i < 9 ? 0 : 3)]), Fraction(1, 8));
        }
    });
    ASSERT_EQ(rhythm(m1), "3:2[ 3:2[ 3:2[8 8 8] 3:2[8 8 8] 3:2[8 8 8]] 3:2[ 3:2[8 8 8] 3:2[8 8 8] 3:2[8 8 8]] r2]");
    score->select(chordRestAt(m1, 9), SelectType::SINGLE);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction& tx) {
        EditBeam::setBeamMode(tx, score, BeamMode::BEGIN);
    });
    const Tuplet* second = toTuplet(chordRestAt(m1, 0)->topTuplet()->elements().at(1));
    ASSERT_FALSE(second->isUp());

    // only the first note of the group moved to the staff below: the second quarter triplet goes above,
    // although its stems are still down and its beam isn't cross-staff
    moveToStaffBelow(m1, 0, 1);
    ASSERT_FALSE(second->cross());
    ASSERT_FALSE(toChord(chordRestAt(m1, 9))->up());
    ASSERT_FALSE(toChord(chordRestAt(m1, 9))->beam()->cross());
    EXPECT_TRUE(second->isUp());

    delete score;
}

//-----------------------------------------
//    nestedTupletsOuterDirectionCrossStaffBeam
//     where a nested group is under a cross-staff beam, the outer tuplet
//     doesn't take its side from its nested chords
//-----------------------------------------

TEST_F(Engraving_TupletTests, nestedTupletsOuterDirectionCrossStaffBeam)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    addSecondStaff(score, false);
    // D4 E4 F4: stems up
    Measure* m1 = score->firstMeasure();
    Tuplet* outer = addNestedTriplets(m1, { 62, 64, 65 });
    ASSERT_TRUE(outer);
    ASSERT_TRUE(outer->isUp());

    // a G4 beamed to the group and moved to the staff below: no note of the group is cross-staff, but the
    // cross-staff beam turns its stems down, and the outer tuplet stays above
    addEighthJoinedToBeam(m1, 9, 67);
    moveToStaffBelow(m1, 9, 10);
    ASSERT_FALSE(outer->cross());
    const Beam* beam = toChord(chordRestAt(m1, 0))->beam();
    ASSERT_TRUE(beam);
    ASSERT_EQ(beam, toChord(chordRestAt(m1, 9))->beam());
    ASSERT_TRUE(beam->cross());
    ASSERT_FALSE(toChord(chordRestAt(m1, 0))->up());
    EXPECT_TRUE(outer->isUp());

    delete score;
}

//-----------------------------------------
//    nestedTupletsOppositeSideVoiceAfter
//     the style still applies where another voice
//     starts only after the outer tuplet
//-----------------------------------------

TEST_F(Engraving_TupletTests, nestedTupletsOppositeSideVoiceAfter)
{
    MasterScore* score = ScoreRW::readScore(TUPLET_DATA_DIR + "empty.mscx");
    ASSERT_TRUE(score);
    // E4 F4 G4: stems up, in the first half of the bar
    Measure* m1 = score->firstMeasure();
    Tuplet* outer = addNestedTriplets(m1, { 64, 65, 67 });
    ASSERT_TRUE(outer);

    // a note in voice 2 in the second half, and no voice 2 rests before it
    Segment* afterTuplets = m1->findSegment(SegmentType::ChordRest, m1->tick() + outer->ticks());
    ASSERT_TRUE(afterTuplets);
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        score->undoChangeStyleVal(Sid::tupletNestedOppositeSide, true);
        score->setNoteRest(afterTuplets, 1, NoteVal(60), Fraction(1, 4));
    });
    score->transactionManager()->transaction(TranslatableString::untranslatable("Tuplet tests"), [&](Transaction&) {
        for (Segment* s = m1->first(SegmentType::ChordRest); s != afterTuplets; s = s->next(SegmentType::ChordRest)) {
            if (EngravingItem* rest = s->element(1)) {
                score->deleteItem(rest);
            }
        }
    });
    ASSERT_TRUE(m1->hasVoices(0));
    ASSERT_FALSE(m1->hasVoices(0, outer->tick(), outer->ticks()));

    EXPECT_TRUE(outer->isUp());
    for (const DurationElement* e : outer->elements()) {
        EXPECT_FALSE(toTuplet(e)->isUp());
    }

    delete score;
}
